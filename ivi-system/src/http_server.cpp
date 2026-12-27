#include "http_server.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>

namespace ivi {

namespace {

std::string contentTypeFor(const std::string& path) {
    if (path.size() >= 5 && path.compare(path.size() - 5, 5, ".html") == 0) {
        return "text/html; charset=utf-8";
    }
    if (path.size() >= 4 && path.compare(path.size() - 4, 4, ".css") == 0) {
        return "text/css; charset=utf-8";
    }
    if (path.size() >= 3 && path.compare(path.size() - 3, 3, ".js") == 0) {
        return "application/javascript; charset=utf-8";
    }
    if (path.size() >= 4 && path.compare(path.size() - 4, 4, ".svg") == 0) {
        return "image/svg+xml";
    }
    return "application/octet-stream";
}

bool isSafeRelativeName(const std::string& rel) {
    if (rel.empty()) return false;
    if (rel.find("..") != std::string::npos) return false;
    if (rel.find('\\') != std::string::npos) return false;
    if (rel.find('\0') != std::string::npos) return false;
    if (rel[0] == '/') return false;
    return true;
}

}  // namespace

HttpServer::HttpServer(IviController& controller, std::string webDir)
    : controller_(controller), webDir_(std::move(webDir)) {}

HttpServer::~HttpServer() {
    stop();
}

void HttpServer::stop() {
    running_.store(false);
    if (listenFd_ >= 0) {
        ::close(listenFd_);
        listenFd_ = -1;
    }
}

HttpResponse HttpServer::serveStatic(const std::string& urlPath) {
    std::string rel = (urlPath == "/" || urlPath.empty()) ? "index.html" : urlPath.substr(1);
    const size_t q = rel.find('?');
    if (q != std::string::npos) rel = rel.substr(0, q);
    if (!isSafeRelativeName(rel)) {
        return {400, "Bad Request", "application/json; charset=utf-8",
                "{\"error\":\"invalid path\"}"};
    }

    const std::string fullPath = webDir_ + "/" + rel;
    std::ifstream ifs(fullPath, std::ios::binary);
    if (!ifs) {
        return {404, "Not Found", "application/json; charset=utf-8",
                "{\"error\":\"file not found\"}"};
    }
    std::ostringstream buf;
    buf << ifs.rdbuf();
    return {200, "OK", contentTypeFor(rel), buf.str()};
}

HttpResponse HttpServer::route(const HttpRequest& req) {
    std::string path = req.path;
    const size_t q = path.find('?');
    if (q != std::string::npos) path = path.substr(0, q);

    if (path == "/api/state") {
        if (req.method != "GET") {
            return {405, "Method Not Allowed", "application/json; charset=utf-8",
                    "{\"error\":\"GET required\"}"};
        }
        return {200, "OK", "application/json; charset=utf-8", controller_.stateJson()};
    }

    if (path == "/api/mode" || path == "/api/action" || path == "/api/scenario") {
        if (req.method != "POST") {
            return {405, "Method Not Allowed", "application/json; charset=utf-8",
                    "{\"error\":\"POST required\"}"};
        }
        bool ok = false;
        std::string err;
        std::string payload;
        if (path == "/api/mode") {
            payload = controller_.handleMode(req.body, ok, err);
        } else if (path == "/api/action") {
            payload = controller_.handleAction(req.body, ok, err);
        } else {
            payload = controller_.handleScenario(req.body, ok, err);
        }
        if (!ok) {
            return {400, "Bad Request", "application/json; charset=utf-8",
                    "{\"error\":\"" + jsonEscape(err) + "\"}"};
        }
        return {200, "OK", "application/json; charset=utf-8", payload};
    }

    if (req.method == "GET" || req.method == "HEAD") {
        HttpResponse res = serveStatic(path);
        if (req.method == "HEAD") res.body.clear();
        return res;
    }

    return {404, "Not Found", "application/json; charset=utf-8", "{\"error\":\"not found\"}"};
}

std::string HttpServer::formatResponse(const HttpResponse& res) {
    std::ostringstream oss;
    oss << "HTTP/1.1 " << res.statusCode << " " << res.statusText << "\r\n";
    oss << "Content-Type: " << res.contentType << "\r\n";
    oss << "Content-Length: " << res.body.size() << "\r\n";
    oss << "Cache-Control: no-store\r\n";
    oss << "Connection: close\r\n\r\n";
    oss << res.body;
    return oss.str();
}

bool HttpServer::readRequest(int clientFd, HttpRequest& outReq) {
    std::string raw;
    char buf[4096];
    size_t headerEnd = std::string::npos;
    size_t contentLength = 0;

    while (raw.size() < 65536) {
        const ssize_t n = ::recv(clientFd, buf, sizeof(buf), 0);
        if (n <= 0) break;
        raw.append(buf, static_cast<size_t>(n));
        if (headerEnd == std::string::npos) {
            headerEnd = raw.find("\r\n\r\n");
            if (headerEnd != std::string::npos) {
                std::string headersLower = raw.substr(0, headerEnd);
                std::transform(headersLower.begin(), headersLower.end(), headersLower.begin(),
                               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                const std::string clKey = "content-length:";
                const size_t clPos = headersLower.find(clKey);
                if (clPos != std::string::npos) {
                    size_t p = clPos + clKey.size();
                    while (p < headersLower.size() && headersLower[p] == ' ') ++p;
                    contentLength = static_cast<size_t>(std::strtoul(headersLower.c_str() + p, nullptr, 10));
                }
            }
        }
        if (headerEnd != std::string::npos && raw.size() >= headerEnd + 4 + contentLength) {
            break;
        }
    }

    if (headerEnd == std::string::npos) return false;
    const size_t lineEnd = raw.find("\r\n");
    if (lineEnd == std::string::npos) return false;
    std::istringstream firstLine(raw.substr(0, lineEnd));
    if (!(firstLine >> outReq.method >> outReq.path)) return false;
    if (contentLength > 0 && raw.size() >= headerEnd + 4) {
        outReq.body = raw.substr(headerEnd + 4, contentLength);
    } else {
        outReq.body.clear();
    }
    return true;
}

void HttpServer::writeAll(int fd, const std::string& data) {
    size_t sent = 0;
    while (sent < data.size()) {
        const ssize_t n = ::send(fd, data.data() + sent, data.size() - sent, 0);
        if (n <= 0) break;
        sent += static_cast<size_t>(n);
    }
}

bool HttpServer::serve(const std::string& host, uint16_t port) {
    listenFd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listenFd_ < 0) return false;

    int opt = 1;
    ::setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (::inet_pton(AF_INET, host.c_str(), &addr.sin_addr) <= 0) {
        stop();
        return false;
    }
    if (::bind(listenFd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        stop();
        return false;
    }
    if (::listen(listenFd_, 16) < 0) {
        stop();
        return false;
    }

    running_.store(true);
    std::cout << "IVI Simulator Server listening on http://" << host << ":" << port
              << " (webDir=" << webDir_ << ")" << std::endl;

    while (running_.load()) {
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);
        int clientFd = ::accept(listenFd_, reinterpret_cast<sockaddr*>(&clientAddr), &clientLen);
        if (clientFd < 0) {
            if (!running_.load()) break;
            if (errno == EINTR) continue;
            break;
        }
        HttpRequest req;
        if (readRequest(clientFd, req)) {
            HttpResponse res = route(req);
            writeAll(clientFd, formatResponse(res));
        } else {
            HttpResponse bad{400, "Bad Request", "application/json; charset=utf-8",
                             "{\"error\":\"malformed request\"}"};
            writeAll(clientFd, formatResponse(bad));
        }
        ::close(clientFd);
    }
    return true;
}

}  // namespace ivi

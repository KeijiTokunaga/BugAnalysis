#pragma once

#include <atomic>
#include <cstdint>
#include <string>

#include "ivi_controller.hpp"

namespace ivi {

struct HttpRequest {
    std::string method;
    std::string path;
    std::string body;
};

struct HttpResponse {
    int statusCode = 200;
    std::string statusText = "OK";
    std::string contentType = "application/json; charset=utf-8";
    std::string body;
};

class HttpServer {
public:
    HttpServer(IviController& controller, std::string webDir);
    ~HttpServer();

    // 単一HTTPリクエストを処理（ソケット不要で単体テスト可能）
    HttpResponse route(const HttpRequest& req);

    // POSIXソケットで待ち受け開始（stop() までブロック）
    bool serve(const std::string& host, uint16_t port);
    void stop();

    static std::string formatResponse(const HttpResponse& res);

private:
    IviController& controller_;
    std::string webDir_;
    std::atomic<bool> running_{false};
    int listenFd_ = -1;

    HttpResponse serveStatic(const std::string& urlPath);
    static bool readRequest(int clientFd, HttpRequest& outReq);
    static void writeAll(int fd, const std::string& data);
};

}  // namespace ivi

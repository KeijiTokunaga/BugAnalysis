#include <csignal>
#include <cstdlib>
#include <iostream>
#include <string>

#include "http_server.hpp"

namespace {

ivi::HttpServer* gServer = nullptr;

void handleSignal(int) {
    if (gServer) {
        gServer->stop();
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    std::string host = "127.0.0.1";
    uint16_t port = 8080;
    std::string webDir = "web";
    ivi::Mode mode = ivi::Mode::Guarded;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if ((arg == "--port" || arg == "-p") && i + 1 < argc) {
            port = static_cast<uint16_t>(std::atoi(argv[++i]));
        } else if (arg == "--host" && i + 1 < argc) {
            host = argv[++i];
        } else if (arg == "--web" && i + 1 < argc) {
            webDir = argv[++i];
        } else if (arg == "--baseline") {
            mode = ivi::Mode::Baseline;
        }
    }

    ivi::IviController controller(mode);
    ivi::HttpServer server(controller, webDir);
    gServer = &server;
    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);

    if (!server.serve(host, port)) {
        std::cerr << "Failed to start IVI HTTP server on " << host << ":" << port << "\n";
        return 1;
    }
    return 0;
}

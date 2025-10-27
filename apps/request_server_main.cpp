#include "server/RequestServer.hpp"
#include "util/Logger.hpp"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#endif

#include <csignal>
#include <atomic>

static std::atomic<bool> g_stopFlag{false};

static void sigHandler(int) {
    g_stopFlag.store(true);
}

int main() {
#ifdef _WIN32
    WSADATA wsaData;
    int wsaerr = WSAStartup(MAKEWORD(2,2), &wsaData);
    if (wsaerr != 0) {
        util::Logger::instance().log(util::Logger::Level::Error,
            "WSAStartup failed");
        return 1;
    }
#else
    std::signal(SIGINT, sigHandler);
    std::signal(SIGTERM, sigHandler);
#endif

    util::Logger::instance().log(util::Logger::Level::Info,
        "Starting request server on 0.0.0.0:6000 with 4 worker threads");

    server::RequestServer srv{"0.0.0.0", 6000, 4};

    // run in separate thread? We'll just run start() in main,
    // and rely on Ctrl+C to kill process on POSIX.
    // For Windows, you can just close console.
    srv.start();

    // If we ever wanted graceful external shutdown:
    if (g_stopFlag.load()) {
        srv.stop();
    }

#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}

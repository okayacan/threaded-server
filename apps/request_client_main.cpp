#include "net/TcpSocket.hpp"
#include "util/Logger.hpp"

#include <thread>
#include <iostream>
#include <string>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#endif

int main() {

#ifdef _WIN32
    WSADATA wsaData;
    int wsaerr = WSAStartup(MAKEWORD(2,2), &wsaData);
    if (wsaerr != 0) {
        util::Logger::instance().log(util::Logger::Level::Error,
            "WSAStartup failed");
        return 1;
    }

    SOCKET s = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        std::cerr << "socket failed\n";
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(6000);
    ::inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (::connect(s, reinterpret_cast<sockaddr*>(&addr),
                  sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "connect failed\n";
        return 1;
    }

    net::TcpSocket sock(s);
#else
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        std::cerr << "socket failed\n";
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(6000);
    ::inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (::connect(fd, reinterpret_cast<sockaddr*>(&addr),
                  sizeof(addr)) < 0) {
        std::cerr << "connect failed: " << std::strerror(errno) << "\n";
        return 1;
    }

    net::TcpSocket sock(fd);
#endif

    // reader thread
    std::thread reader([&sock]() {
        std::string partial;
        uint8_t buf[1024];
        while (true) {
            try {
                auto [status, n] = sock.recv(buf, sizeof(buf));
                if (status == net::RecvStatus::Closed) {
                    std::cout << "\n[server closed]\n";
                    break;
                }
                if (status == net::RecvStatus::NoData) {
#ifdef _WIN32
                    Sleep(10);
#else
                    usleep(10 * 1000);
#endif
                    continue;
                }
                if (status == net::RecvStatus::Data && n > 0) {
                    partial.append(reinterpret_cast<const char*>(buf), n);
                    // print full lines
                    for (;;) {
                        auto pos = partial.find('\n');
                        if (pos == std::string::npos) break;
                        std::string line = partial.substr(0, pos);
                        partial.erase(0, pos+1);
                        std::cout << line << "\n";
                    }
                }
            } catch (...) {
                break;
            }
        }
    });

    std::cout << "Enter commands like:\n";
    std::cout << "ADD 2 3\nMUL 4 5\nECHO hello world\n\n";

    // writer loop
    std::string line;
    while (std::getline(std::cin, line)) {
        line.push_back('\n');
        sock.send(line);
    }

    sock.close();
    reader.join();

#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}

#pragma once
#include "net/ISocket.hpp"
#include "net/SocketError.hpp"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <cstdint>
#endif

namespace net {

class TcpSocket final : public ISocket {
public:
#ifdef _WIN32
    explicit TcpSocket(SOCKET s);
#else
    explicit TcpSocket(int fd);
#endif

    TcpSocket(TcpSocket&& other) noexcept;
    TcpSocket& operator=(TcpSocket&& other) noexcept;
    ~TcpSocket() override;

    std::pair<RecvStatus, std::size_t>
    recv(void* buffer, std::size_t maxBytes) override;

    std::size_t send(std::string_view data) override;

    int fd() const noexcept override;
    void close() noexcept override;

private:
#ifdef _WIN32
    SOCKET m_socket = INVALID_SOCKET;
    void ensureValid() const;
    void setNonBlocking(SOCKET s);
#else
    int m_fd{-1};
    void ensureValid() const;
    void setNonBlocking(int fd);
#endif
};

} // namespace net

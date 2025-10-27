#include "net/TcpSocket.hpp"
#include "util/Logger.hpp"

#include <cstring>
#include <stdexcept>

#ifdef _WIN32

namespace net {

void TcpSocket::setNonBlocking(SOCKET s) {
    u_long mode = 1;
    if (ioctlsocket(s, FIONBIO, &mode) != 0) {
        throw SocketError("ioctlsocket(FIONBIO) failed");
    }
}

void TcpSocket::ensureValid() const {
    if (m_socket == INVALID_SOCKET) {
        throw SocketError("TcpSocket: socket is closed");
    }
}

TcpSocket::TcpSocket(SOCKET s)
    : m_socket(s)
{
    if (m_socket == INVALID_SOCKET) {
        throw SocketError("TcpSocket: invalid SOCKET");
    }
    setNonBlocking(m_socket);
}

TcpSocket::TcpSocket(TcpSocket&& other) noexcept
    : m_socket(other.m_socket)
{
    other.m_socket = INVALID_SOCKET;
}

TcpSocket& TcpSocket::operator=(TcpSocket&& other) noexcept {
    if (this != &other) {
        close();
        m_socket = other.m_socket;
        other.m_socket = INVALID_SOCKET;
    }
    return *this;
}

TcpSocket::~TcpSocket() {
    close();
}

std::pair<RecvStatus, std::size_t>
TcpSocket::recv(void* buffer, std::size_t maxBytes) {
    ensureValid();
    int n = ::recv(m_socket, static_cast<char*>(buffer), (int)maxBytes, 0);
    if (n == 0) {
        return {RecvStatus::Closed, 0};
    }
    if (n == SOCKET_ERROR) {
        int err = WSAGetLastError();
        if (err == WSAEWOULDBLOCK) {
            return {RecvStatus::NoData, 0};
        }
        throw SocketError("recv failed");
    }
    return {RecvStatus::Data, (std::size_t)n};
}

std::size_t TcpSocket::send(std::string_view data) {
    ensureValid();
    int n = ::send(m_socket, data.data(), (int)data.size(), 0);
    if (n == SOCKET_ERROR) {
        int err = WSAGetLastError();
        if (err == WSAEWOULDBLOCK) {
            return 0;
        }
        throw SocketError("send failed");
    }
    return static_cast<std::size_t>(n);
}

int TcpSocket::fd() const noexcept {
    return static_cast<int>(m_socket);
}

void TcpSocket::close() noexcept {
    if (m_socket != INVALID_SOCKET) {
        ::closesocket(m_socket);
        m_socket = INVALID_SOCKET;
    }
}

} // namespace net

#else // POSIX

#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <errno.h>

namespace net {

void TcpSocket::setNonBlocking(int fd_) {
    int flags = ::fcntl(fd_, F_GETFL, 0);
    if (flags < 0) {
        throw std::runtime_error("fcntl(F_GETFL) failed");
    }
    if (::fcntl(fd_, F_SETFL, flags | O_NONBLOCK) < 0) {
        throw std::runtime_error("fcntl(F_SETFL) O_NONBLOCK failed");
    }
}

void TcpSocket::ensureValid() const {
    if (m_fd < 0) {
        throw SocketError("TcpSocket: socket is closed");
    }
}

TcpSocket::TcpSocket(int fd)
    : m_fd(fd)
{
    if (m_fd < 0) {
        throw SocketError("TcpSocket: invalid fd");
    }
    setNonBlocking(m_fd);
}

TcpSocket::TcpSocket(TcpSocket&& other) noexcept
    : m_fd(other.m_fd)
{
    other.m_fd = -1;
}

TcpSocket& TcpSocket::operator=(TcpSocket&& other) noexcept {
    if (this != &other) {
        close();
        m_fd = other.m_fd;
        other.m_fd = -1;
    }
    return *this;
}

TcpSocket::~TcpSocket() {
    close();
}

std::pair<RecvStatus, std::size_t>
TcpSocket::recv(void* buffer, std::size_t maxBytes) {
    ensureValid();
    ssize_t n = ::recv(m_fd, buffer, maxBytes, 0);
    if (n == 0) {
        return {RecvStatus::Closed, 0};
    }
    if (n < 0) {
        if (errno == EWOULDBLOCK || errno == EAGAIN) {
            return {RecvStatus::NoData, 0};
        }
        throw SocketError(std::string("recv failed: ") + ::strerror(errno));
    }
    return {RecvStatus::Data, (std::size_t)n};
}

std::size_t TcpSocket::send(std::string_view data) {
    ensureValid();
    ssize_t n = ::send(m_fd, data.data(), data.size(), 0);
    if (n < 0) {
        if (errno == EWOULDBLOCK || errno == EAGAIN) {
            return 0;
        }
        throw SocketError(std::string("send failed: ") + ::strerror(errno));
    }
    return static_cast<std::size_t>(n);
}

int TcpSocket::fd() const noexcept {
    return m_fd;
}

void TcpSocket::close() noexcept {
    if (m_fd >= 0) {
        ::close(m_fd);
        m_fd = -1;
    }
}

} // namespace net
#endif

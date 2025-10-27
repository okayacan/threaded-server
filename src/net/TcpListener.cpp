#include "net/TcpListener.hpp"
#include "net/TcpSocket.hpp"
#include "net/SocketError.hpp"
#include "util/Logger.hpp"

#include <stdexcept>
#include <cstring>

#ifdef _WIN32
namespace {
SOCKET make_socket() {
    SOCKET s = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        throw net::SocketError("socket() failed");
    }
    return s;
}
void setReuse(SOCKET s) {
    BOOL yes = TRUE;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));
}
void setNonBlocking(SOCKET s) {
    u_long mode = 1;
    if (ioctlsocket(s, FIONBIO, &mode) != 0) {
        throw net::SocketError("ioctlsocket(FIONBIO) failed");
    }
}
}
#else
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <errno.h>

namespace {
int make_socket() {
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        throw net::SocketError("socket() failed");
    }
    return fd;
}
void setReuse(int fd) {
    int yes = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
}
void setNonBlocking(int fd) {
    int flags = ::fcntl(fd, F_GETFL, 0);
    if (flags < 0) throw std::runtime_error("fcntl(F_GETFL) failed");
    if (::fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        throw std::runtime_error("fcntl(F_SETFL) O_NONBLOCK failed");
    }
}
}
#endif

namespace net {

TcpListener::TcpListener(const std::string& bindAddress, unsigned short port) {
#ifdef _WIN32
    SOCKET s = make_socket();
    setReuse(s);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (::inet_pton(AF_INET, bindAddress.c_str(), &addr.sin_addr) <= 0) {
        ::closesocket(s);
        throw SocketError("inet_pton failed for bind address");
    }

    if (::bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        ::closesocket(s);
        throw SocketError("bind failed");
    }

    if (::listen(s, SOMAXCONN) == SOCKET_ERROR) {
        ::closesocket(s);
        throw SocketError("listen failed");
    }

    setNonBlocking(s);
    m_socket = (unsigned long)s;
#else
    int fd = make_socket();
    setReuse(fd);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (::inet_pton(AF_INET, bindAddress.c_str(), &addr.sin_addr) <= 0) {
        ::close(fd);
        throw SocketError("inet_pton failed for bind address");
    }

    if (::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        ::close(fd);
        throw SocketError(std::string("bind failed: ") + ::strerror(errno));
    }

    if (::listen(fd, SOMAXCONN) < 0) {
        ::close(fd);
        throw SocketError(std::string("listen failed: ") + ::strerror(errno));
    }

    setNonBlocking(fd);
    m_fd = fd;
#endif
}

TcpListener::~TcpListener() {
    close();
}

TcpListener::TcpListener(TcpListener&& other) noexcept {
#ifdef _WIN32
    m_socket = other.m_socket;
    other.m_socket = (unsigned long)(~0u);
#else
    m_fd = other.m_fd;
    other.m_fd = -1;
#endif
}

TcpListener& TcpListener::operator=(TcpListener&& other) noexcept {
    if (this != &other) {
        close();
#ifdef _WIN32
        m_socket = other.m_socket;
        other.m_socket = (unsigned long)(~0u);
#else
        m_fd = other.m_fd;
        other.m_fd = -1;
#endif
    }
    return *this;
}

std::optional<TcpSocket> TcpListener::accept() {
#ifdef _WIN32
    SOCKET s = (SOCKET)m_socket;
    if (s == INVALID_SOCKET) {
        return std::nullopt;
    }

    SOCKET client = ::accept(s, nullptr, nullptr);
    if (client == INVALID_SOCKET) {
        int err = WSAGetLastError();
        if (err == WSAEWOULDBLOCK) {
            return std::nullopt;
        }
        throw SocketError("accept failed");
    }
    return TcpSocket{client};
#else
    if (m_fd < 0) return std::nullopt;

    int clientFd = ::accept(m_fd, nullptr, nullptr);
    if (clientFd < 0) {
        if (errno == EWOULDBLOCK || errno == EAGAIN) {
            return std::nullopt;
        }
        throw SocketError(std::string("accept failed: ") + ::strerror(errno));
    }
    return TcpSocket{clientFd};
#endif
}

int TcpListener::fd() const noexcept {
#ifdef _WIN32
    return (int)m_socket;
#else
    return m_fd;
#endif
}

void TcpListener::close() noexcept {
#ifdef _WIN32
    SOCKET s = (SOCKET)m_socket;
    if (s != INVALID_SOCKET && s != (SOCKET)(~0u)) {
        ::closesocket(s);
    }
    m_socket = (unsigned long)(~0u);
#else
    if (m_fd >= 0) {
        ::close(m_fd);
        m_fd = -1;
    }
#endif
}

} // namespace net

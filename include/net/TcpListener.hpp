#pragma once
#include <string>
#include <optional>

namespace net {

class TcpSocket;

class TcpListener {
public:
    TcpListener(const std::string& bindAddress, unsigned short port);
    ~TcpListener();

    TcpListener(const TcpListener&) = delete;
    TcpListener& operator=(const TcpListener&) = delete;
    TcpListener(TcpListener&&) noexcept;
    TcpListener& operator=(TcpListener&&) noexcept;

    std::optional<TcpSocket> accept();

    int fd() const noexcept;
    void close() noexcept;

private:
#ifdef _WIN32
    unsigned long m_socket = (unsigned long)(~0u);
#else
    int m_fd{-1};
#endif
};

} // namespace net

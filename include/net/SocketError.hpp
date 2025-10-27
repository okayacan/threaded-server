#pragma once
#include <stdexcept>
#include <string>

namespace net {

class SocketError : public std::runtime_error {
public:
    explicit SocketError(const std::string& what)
        : std::runtime_error(what) {}
};

} // namespace net

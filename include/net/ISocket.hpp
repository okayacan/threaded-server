#pragma once
#include <cstddef>
#include <string_view>
#include <utility>

namespace net {

enum class RecvStatus {
    NoData,
    Closed,
    Data
};

class ISocket {
public:
    virtual ~ISocket() = default;

    virtual std::pair<RecvStatus, std::size_t>
    recv(void* buffer, std::size_t maxBytes) = 0;

    virtual std::size_t send(std::string_view data) = 0;

    virtual int fd() const noexcept = 0;

    virtual void close() noexcept = 0;
};

} // namespace net

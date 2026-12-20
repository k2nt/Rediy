#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "util/util.h"

namespace Net
{

struct TcpServerConfig
{
    TcpServerConfig(
        std::string address = "127.0.0.1",
        std::uint16_t port = 6769,
        int maxConnections = 16,
        std::size_t readBufferSizeBytes = Util::Kilobytes(1),
        bool reuseAddress = true);

    const std::string Address;
    const std::uint16_t Port;
    const int MaxConnections;
    const std::size_t ReadBufferSizeBytes;
    const bool ReuseAddress;

private:
    void validate() const;
};

}

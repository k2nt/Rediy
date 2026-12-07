#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "net/default/default.h"

namespace Net
{

struct TcpServerConfig
{
    std::string address = Net::Default::LOOPBACK_ADDRESS;
    std::uint16_t port = Net::Default::SERVER_PORT;
    int maxConnections = Net::Default::MAX_CONNECTIONS;
    std::size_t readBufferSizeBytes = Net::Default::BUFFER_SIZE_BYTES;
    bool reuseAddress = true;
};

void ValidateTcpServerConfig(const TcpServerConfig& config);

}

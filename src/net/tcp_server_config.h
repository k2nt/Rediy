#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "net/constant/constant.h"

namespace Net
{

struct TcpServerConfig
{
    std::string address = Net::Constant::LOOPBACK_ADDRESS;
    std::uint16_t port = Net::Constant::SERVER_PORT;
    int maxConnections = Net::Constant::MAX_CONNECTIONS;
    std::size_t readBufferSizeBytes = Net::Constant::BUFFER_SIZE_BYTES;
    bool reuseAddress = true;
};

void ValidateTcpServerConfig(const TcpServerConfig& config);

}

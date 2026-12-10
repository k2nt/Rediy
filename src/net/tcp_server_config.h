#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "net/constant/constant.h"

namespace Net
{

struct TcpServerConfig
{
    std::string Address{Net::Constant::LOOPBACK_ADDRESS};
    std::uint16_t Port = Net::Constant::SERVER_PORT;
    int MaxConnections = Net::Constant::MAX_CONNECTIONS;
    std::size_t ReadBufferSizeBytes = Net::Constant::BUFFER_SIZE_BYTES;
    bool ReuseAddress = true;
};

void ValidateTcpServerConfig(const TcpServerConfig& config);

}

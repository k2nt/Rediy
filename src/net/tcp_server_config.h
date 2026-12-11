#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "util/util.h"

namespace Net
{

struct TcpServerConfig
{
    std::string Address{"127.0.0.1"};
    std::uint16_t Port = 6769;
    int MaxConnections = 16;
    std::size_t ReadBufferSizeBytes = Util::Kilobytes(1);
    bool ReuseAddress = true;
};

void ValidateTcpServerConfig(const TcpServerConfig& config);

}

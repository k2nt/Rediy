#pragma once

#include "logging/log_config.h"
#include "net/tcp_server_config.h"
#include "resp/resp_config.h"

namespace Config
{

struct RediyConfig
{
    Net::TcpServerConfig Server{};
    Resp::Limits DataLimits{};
    Logging::LogConfig Log{};

    void Validate() const;
};

}

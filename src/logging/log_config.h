#pragma once

#include "logging/log_level.h"

namespace Logging
{

struct LogConfig
{
    LogLevel MinLevel = LogLevel::Info;
    bool UseTerminalColor = true;
};

void ValidateLogConfig(const LogConfig& config);

}

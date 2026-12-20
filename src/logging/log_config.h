#pragma once

#include "logging/log_level.h"

namespace Logging
{

struct LogConfig
{
    LogConfig(
        LogLevel minLevel = LogLevel::Info,
        bool useTerminalColor = true);

    const LogLevel MinLevel;
    const bool UseTerminalColor;

private:
    void validate() const;
};

}

#include <stdexcept>

#include "log_config.h"

namespace Logging
{

LogConfig::LogConfig(LogLevel minLevel, bool useTerminalColor)
    : MinLevel(minLevel), UseTerminalColor(useTerminalColor)
{
    this->validate();
}

void LogConfig::validate() const
{
    if (!IsValidLogLevel(this->MinLevel))
    {
        throw std::invalid_argument("Invalid log level");
    }
}

}

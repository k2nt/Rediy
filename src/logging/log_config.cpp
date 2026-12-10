#include <stdexcept>

#include "log_config.h"

namespace Logging
{

void ValidateLogConfig(const LogConfig& config)
{
    if (!IsValidLogLevel(config.MinLevel))
    {
        throw std::invalid_argument("Invalid log level");
    }
}

}

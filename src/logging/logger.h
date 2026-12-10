#pragma once

#include <iosfwd>
#include <string_view>

#include "log_config.h"
#include "log_level.h"

namespace Logging
{

/**
 * Logger class responsible for logging messages with different severity levels.
 */
class Logger
{
public:
    explicit Logger(
        std::ostream& output,
        bool isTerminalColor = true,
        LogLevel minLevel = LogLevel::Debug);

    explicit Logger(std::ostream& output, const LogConfig& config);

    void LogDebug(std::string_view message);

    void LogInfo(std::string_view message);

    void LogWarning(std::string_view message);

    void LogError(std::string_view message);

private:
    void log(LogLevel level, std::string_view message);

private:
    std::ostream& m_output;
    bool m_isTerminalColor;
    LogLevel m_minLevel;
};

}

#include <format>
#include <chrono>
#include <ostream>

#include "logger.h"
#include "log_level.h"

namespace Logging
{

Logger::Logger(std::ostream& output, bool isTerminalColor, LogLevel minLevel)
    : m_output(output),
      m_isTerminalColor(isTerminalColor),
      m_minLevel(minLevel) {}

Logger::Logger(std::ostream& output, const LogConfig& config)
    : m_output(output),
      m_isTerminalColor(config.UseTerminalColor),
      m_minLevel(config.MinLevel) {}

void Logger::LogDebug(std::string_view message)
{
    this->log(LogLevel::Debug, message);
}

void Logger::LogInfo(std::string_view message)
{
    this->log(LogLevel::Info, message);
}

void Logger::LogWarning(std::string_view message)
{
    this->log(LogLevel::Warning, message);
}

void Logger::LogError(std::string_view message)
{
    this->log(LogLevel::Error, message);
}

void Logger::log(LogLevel level, std::string_view message)
{
    if (level < this->m_minLevel)
    {
        return;
    }

    const auto now = std::chrono::floor<std::chrono::seconds>(
        std::chrono::system_clock::now());

    const auto levelName = LogLevelToStringView(level);

    const auto color = this->m_isTerminalColor ? LogLevelTerminalColor(level) : std::string_view{};
    const auto reset = this->m_isTerminalColor ? RESET : std::string_view{};

    this->m_output << std::format(
        "{}{:%FT%TZ} [{}] {}{}\n",
        color, now, levelName, message, reset);
}
    
}

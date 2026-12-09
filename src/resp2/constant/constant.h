#pragma once

#include <string>

namespace Resp2::Constant
{
    // Constants

    inline constexpr std::string CRLF = "\r\n";

    // Defaults

    inline constexpr std::size_t MaxParserArgs = 1024;
    inline constexpr std::size_t MaxBulkSizeBytes = 8 * 1024 * 1024; // 8 MB
}

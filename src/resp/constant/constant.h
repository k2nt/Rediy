#pragma once

#include <cstddef>
#include <string_view>

#include "../../util/util.h"

namespace Resp::Constant
{

inline constexpr char CR = '\r';
inline constexpr char LF = '\n';
inline constexpr std::string_view CRLF = "\r\n";

// RESP limit upper bounds

inline constexpr std::size_t MAX_LINE_LENGTH_BYTES = ::Util::Kilobytes(64);
inline constexpr std::size_t MAX_BULK_LENGTH_BYTES = ::Util::Megabytes(16);
inline constexpr std::size_t MAX_ARRAY_LENGTH = 10'000;
inline constexpr std::size_t MAX_NESTING_DEPTH = 16;

}

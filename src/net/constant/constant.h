#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "util/util.h"

namespace Net::Constant
{

// Defaults

inline constexpr std::string_view LOOPBACK_ADDRESS = "127.0.0.1";
inline constexpr std::uint16_t SERVER_PORT = 5123;
inline constexpr std::size_t BUFFER_SIZE_BYTES = Util::Kilobytes(1);
inline constexpr int MAX_CONNECTIONS = 16;
inline constexpr std::size_t MAX_BUFFER_SIZE_BYTES = Util::Kilobytes(256);

}

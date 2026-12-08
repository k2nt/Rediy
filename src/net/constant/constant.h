#pragma once

#include <cstdint>
#include <string>

namespace Net::Constant
{

// DEFAULT VALUES

inline constexpr std::string LOOPBACK_ADDRESS = "127.0.0.1";
inline constexpr std::uint16_t SERVER_PORT = 5123;
inline constexpr std::size_t BUFFER_SIZE_BYTES = 1024;

// CAPS

inline constexpr int MAX_CONNECTIONS = 16;
inline constexpr std::size_t MAX_BUFFER_SIZE_BYTES = 256 * 1024;  // 256 KB

}

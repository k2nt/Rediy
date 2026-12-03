#pragma once

#include <cstddef>
#include <cstdint>

namespace Net::Defaults
{
    inline constexpr int MAX_PENDING_CONNECTIONS = 16;
    inline constexpr std::uint16_t SERVER_PORT = 5123;
    inline constexpr std::size_t BUFFER_SIZE = 1024;
}

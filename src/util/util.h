#pragma once

#include <cstddef>

namespace Util
{

constexpr std::size_t Kilobytes(std::size_t count) noexcept
{
    return count * 1024;
}

constexpr std::size_t Megabytes(std::size_t count) noexcept
{
    return count * 1024 * 1024;
}

}

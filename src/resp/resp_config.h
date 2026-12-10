#pragma once

#include <cstddef>

#include <util/util.h>

namespace Resp
{

struct Limits
{
    std::size_t MaxLineLengthBytes = ::Util::Kilobytes(4);
    std::size_t MaxBulkSizeBytes = ::Util::Megabytes(1);
    std::size_t MaxArrayLength = 1'000;
    std::size_t MaxNestingDepth = 8;
};

void ValidateLimits(const Limits& limits);

}

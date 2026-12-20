#pragma once

#include <cstddef>

#include <util/util.h>

namespace Resp
{

struct Limits
{
    Limits(
        std::size_t maxLineLengthBytes = ::Util::Kilobytes(4),
        std::size_t maxBulkSizeBytes = ::Util::Megabytes(1),
        std::size_t maxArrayLength = 1'000,
        std::size_t maxNestingDepth = 8);

    const std::size_t MaxLineLengthBytes;
    const std::size_t MaxBulkSizeBytes;
    const std::size_t MaxArrayLength;
    const std::size_t MaxNestingDepth;

private:
    void validate() const;
};

}

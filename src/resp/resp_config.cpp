#include <stdexcept>

#include "resp/constant/constant.h"
#include "resp_config.h"

namespace Resp
{

void ValidateLimits(const Limits& limits)
{
    if (limits.MaxLineLengthBytes == 0)
    {
        throw std::invalid_argument(
            "Max line length must be greater than zero");
    }

    if (limits.MaxLineLengthBytes > Constant::MAX_LINE_LENGTH_BYTES)
    {
        throw std::invalid_argument(
            "Max line length exceeds the maximum allowed limit");
    }

    if (limits.MaxBulkSizeBytes == 0)
    {
        throw std::invalid_argument(
            "Max bulk length must be greater than zero");
    }

    if (limits.MaxBulkSizeBytes > Constant::MAX_BULK_LENGTH_BYTES)
    {
        throw std::invalid_argument(
            "Max bulk length exceeds the maximum allowed limit");
    }

    if (limits.MaxArrayLength == 0)
    {
        throw std::invalid_argument(
            "Max array length must be greater than zero");
    }

    if (limits.MaxArrayLength > Constant::MAX_ARRAY_LENGTH)
    {
        throw std::invalid_argument(
            "Max array length exceeds the maximum allowed limit");
    }

    if (limits.MaxNestingDepth == 0)
    {
        throw std::invalid_argument(
            "Max nesting depth must be greater than zero");
    }

    if (limits.MaxNestingDepth > Constant::MAX_NESTING_DEPTH)
    {
        throw std::invalid_argument(
            "Max nesting depth exceeds the maximum allowed limit");
    }
}

}

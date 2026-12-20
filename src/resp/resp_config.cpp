#include <stdexcept>

#include "resp/constant/constant.h"
#include "resp_config.h"

namespace Resp
{

Limits::Limits(
    std::size_t maxLineLengthBytes,
    std::size_t maxBulkSizeBytes,
    std::size_t maxArrayLength,
    std::size_t maxNestingDepth)
    : MaxLineLengthBytes(maxLineLengthBytes),
      MaxBulkSizeBytes(maxBulkSizeBytes),
      MaxArrayLength(maxArrayLength),
      MaxNestingDepth(maxNestingDepth)
{
    this->validate();
}

void Limits::validate() const
{
    if (this->MaxLineLengthBytes == 0)
    {
        throw std::invalid_argument(
            "Max line length must be greater than zero");
    }

    if (this->MaxLineLengthBytes > Constant::MAX_LINE_LENGTH_BYTES)
    {
        throw std::invalid_argument(
            "Max line length exceeds the maximum allowed limit");
    }

    if (this->MaxBulkSizeBytes == 0)
    {
        throw std::invalid_argument(
            "Max bulk length must be greater than zero");
    }

    if (this->MaxBulkSizeBytes > Constant::MAX_BULK_LENGTH_BYTES)
    {
        throw std::invalid_argument(
            "Max bulk length exceeds the maximum allowed limit");
    }

    if (this->MaxArrayLength == 0)
    {
        throw std::invalid_argument(
            "Max array length must be greater than zero");
    }

    if (this->MaxArrayLength > Constant::MAX_ARRAY_LENGTH)
    {
        throw std::invalid_argument(
            "Max array length exceeds the maximum allowed limit");
    }

    if (this->MaxNestingDepth == 0)
    {
        throw std::invalid_argument(
            "Max nesting depth must be greater than zero");
    }

    if (this->MaxNestingDepth > Constant::MAX_NESTING_DEPTH)
    {
        throw std::invalid_argument(
            "Max nesting depth exceeds the maximum allowed limit");
    }
}

}

#pragma once

#include <cstddef>

#include "constant/constant.h"

namespace Resp2
{

struct ParseLimit
{
    std::size_t MaxArgs = Constant::MaxParserArgs;
    std::size_t MaxBulkSizeBytes = Constant::MaxBulkSizeBytes;
};

}

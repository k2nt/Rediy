#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace Resp2
{

struct ParsedCommand
{
    std::vector<std::string> Args;
    std::size_t BytesConsumed;
};

}

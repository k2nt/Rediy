#pragma once

#include <string_view>

#include "resp/constant/constant.h"

namespace Resp::Util
{

bool ContainsLineBreak(std::string_view s)
{
    return s.contains(Constant::CR) || s.contains(Constant::LF);
}

}

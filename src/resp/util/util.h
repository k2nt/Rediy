#pragma once

#include <string_view>

#include "resp/constant/constant.h"

namespace Resp::Util
{

constexpr bool ContainsLineBreak(std::string_view s) noexcept
{
    return s.contains(Constant::CR) || s.contains(Constant::LF);
}

}

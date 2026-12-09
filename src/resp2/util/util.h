#pragma once

#include <optional>
#include <string_view>

namespace Resp2::Util
{

std::optional<std::size_t> FindCrlf(std::string_view str)
{
    auto pos = str.find("\r\n");
    return (pos == std::string_view::npos) ? std::nullopt : std::optional{pos};
}

bool ExistsCarriageReturn(std::string_view str)
{
    auto pos = str.find('\r');
    return pos != std::string_view::npos;
}

bool ExistsLineFeed(std::string_view str)
{
    auto pos = str.find('\n');
    return pos != std::string_view::npos;
}

}

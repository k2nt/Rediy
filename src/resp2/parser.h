#pragma once

#include <expected>
#include <optional>
#include <string_view>

#include "parsed_command.h"
#include "parser_error.h"
#include "parse_limit.h"

namespace Resp2
{

std::expected<std::optional<ParsedCommand>, ParserError> ParseCommand(
    std::string_view command,
    const ParseLimit& limit
);

}

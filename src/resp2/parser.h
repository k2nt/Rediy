#pragma once

#include <expected>
#include <optional>

#include "parsed_command.h"
#include "parser_error.h"

namespace Resp2
{

std::expected<std::optional<ParsedCommand>, ParserError> ParseString();

}

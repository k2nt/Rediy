#include "parser.h"

namespace Resp2
{

std::expected<std::optional<ParsedCommand>, ParseError> ParseCommand(
    std::string_view command,
    const ParseLimit& limit)
{
    if (command.empty())
    {
        return std::unexpected(ParseError::EmptyCommand);
    }
}

}

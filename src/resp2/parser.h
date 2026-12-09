#pragma once

#include <expected>
#include <optional>
#include <string_view>

#include "parsed_command.h"
#include "parse_error.h"
#include "parse_limit.h"

namespace Resp2
{

/**
 * Parses a single RESP2 command from raw input.
 *
 * Specifically handles nonempty RESP2 arrays of bulk strings
 * (`*<count>\r\n$<len>\r\n<bytes>\r\n...`). Inline commands and all other
 * RESP2 types (such as simple strings, integers, null bulk strings, or nested
 * arrays) are rejected as protocol errors.
 *
 * Only the first complete command in @p command is consumed; trailing bytes
 * belonging to pipelined commands are left untouched and excluded from
 * ParsedCommand::BytesConsumed.
 *
 * @param command Unconsumed raw bytes received from the client; must begin
 *                with a valid RESP2 array of bulk strings.
 * @param limit Maximum allowed argument count and bulk string size.
 * @return An engaged std::optional<ParseCommand> when a complete command is
 *         parsed, std::nullopt when more bytes are needed, or
 *         std::unexpected(ParserError) if the input is not a valid array of
 *         bulk strings or exceeds @p limit.
 */
std::expected<std::optional<ParsedCommand>, ParseError> ParseCommand(
    std::string_view command,
    const ParseLimit& limit
);

}

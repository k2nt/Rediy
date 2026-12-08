#pragma once

#include <string>

#include "reply.h"

namespace Resp2
{

/**
 * Appends a RESP2 reply's wire representation directly to out.
 *
 * Existing contents are preserved. Bulk strings are encoded as binary data,
 * including embedded null bytes and CRLF sequences.
 *
 * @param reply Reply to encode.
 * @param out String receiving the encoded bytes.
 * @throws std::invalid_argument If a SimpleString or Error contains CR or LF.
 */
void AppendEncoded(const Reply& reply, std::string& out);

}

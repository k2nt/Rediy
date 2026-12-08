#pragma once

#include <string>

#include "reply.h"

namespace Resp2
{

// Write directly to output string reference
// Compared to returning a new string, this avoids unnecessary buffers from returning by value

/**
 * Append the encoded representation of a RESP2 reply to the output string.
 *
 * @param reply The Reply object to encode.
 * @param out The string to append the encoded result to.
 */
void AppendEncoded(const Reply& reply, std::string& out);

}

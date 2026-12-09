#pragma once

namespace Resp2
{

enum class ParserError 
{
    InvalidPrefix,
    InvalidLength,
    EmptyArray,
    InvalidCrlf,
    TooManyArgs,
    BulkStringTooLarge
};

};

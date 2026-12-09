#pragma once

namespace Resp2
{

enum class ParseError 
{
    InvalidPrefix,
    InvalidLength,
    EmptyCommand,
    InvalidCrlf,
    TooManyArgs,
    BulkStringTooLarge
};

};

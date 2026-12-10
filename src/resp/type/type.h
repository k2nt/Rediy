#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace Resp::Type
{

struct SimpleString
{
    std::string Value;
};

struct SimpleError
{
    std::string Error;
};

struct Integer
{
    std::int64_t Value;
};

struct BulkString
{
    std::string Value;
};

struct NullBulkString 
{
};

// Forward declaration for Element
struct Element;

struct Aggregate
{
    std::vector<Element> Elements;
};

struct Element
{
    std::variant<
        SimpleString,
        SimpleError,
        Integer,
        BulkString,
        NullBulkString,
        Aggregate> Value;
};

}

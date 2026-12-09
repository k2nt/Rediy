#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace Resp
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

struct NullBulkString {};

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

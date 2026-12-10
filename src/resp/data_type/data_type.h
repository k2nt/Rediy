#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

#include "data_category.h"

namespace Resp::DataType
{

struct SimpleString : SimpleCategory
{
    std::string Value;
};

struct SimpleError : SimpleCategory
{
    std::string Value;
};

struct Integer : SimpleCategory
{
    std::int64_t Value;
};

struct BulkString : BulkCategory
{
    std::string Value;
};

struct NullBulkString : BulkCategory
{
};

// Forward declaration for Element
struct Element;

struct Array : AggregateCategory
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
        Array> Value;
};

}

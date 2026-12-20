#pragma once

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

namespace Resp
{

struct SimpleString
{
    explicit SimpleString(std::string value = {});

    const std::string Value;

private:
    void validate() const;
};

struct SimpleError
{
    explicit SimpleError(std::string value = {});

    const std::string Value;

private:
    void validate() const;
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

struct Array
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

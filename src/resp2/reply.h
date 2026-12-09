#pragma once

#include <variant>
#include <string>
#include <cstdint>
#include <vector>

namespace Resp2
{

// Classes here follows the Data Transfer Object (DTO) pattern.
// They are simple structs used to represent RESP2 reply types.
// They do not contain any business logic and are only used for data representation.
// Extra functionalities are supported by utilitiy functions to help separate data from behavior.

struct SimpleString
{
    std::string Value;
};

struct SimpleError
{
    std::string Value;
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

// Forward declaration of Reply struct to be used in Array struct
struct Reply;

struct Array
{
    std::vector<Reply> Elements;
};

struct Reply
{
    // std::variant is a C++17 feature that allows a variable to be one of several types
    // Use `#include <variant>`
    // Use `bool std::holds_alternative<T>(value)` to check if variable is of type T
    // Use `T std::get<T>(value)` to get the value if it is of type T
    // Use `std::get_if<T>(&value)` to get a pointer to the value if it is of type T, or nullptr otherwise
    // Use `std::visit(visitor, value)` to apply a visitor to the value based on its type
    std::variant<
        SimpleString,
        SimpleError,
        Integer,
        BulkString,
        NullBulkString,
        Array> Value;
};

}

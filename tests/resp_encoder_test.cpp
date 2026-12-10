#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>

#include "resp/encoder.h"

namespace
{

std::string Encode(
    const Resp::DataType::Element& element,
    const Resp::Limits& limits = {})
{
    std::string output;
    Resp::AppendEncoded(element, output, limits);
    return output;
}

}

TEST(RespEncoder, EncodesSimpleString)
{
    EXPECT_EQ(
        Encode(Resp::DataType::Element{Resp::DataType::SimpleString{"OK"}}),
        "+OK\r\n");

    EXPECT_EQ(
        Encode(Resp::DataType::Element{Resp::DataType::SimpleString{""}}),
        "+\r\n");
}

TEST(RespEncoder, EncodesSimpleError)
{
    EXPECT_EQ(
        Encode(Resp::DataType::Element{
            Resp::DataType::SimpleError{"ERR unknown command"}}),
        "-ERR unknown command\r\n");

    EXPECT_EQ(
        Encode(Resp::DataType::Element{Resp::DataType::SimpleError{""}}),
        "-\r\n");
}

TEST(RespEncoder, EncodesInteger)
{
    EXPECT_EQ(
        Encode(Resp::DataType::Element{Resp::DataType::Integer{0}}),
        ":0\r\n");

    EXPECT_EQ(
        Encode(Resp::DataType::Element{Resp::DataType::Integer{1000}}),
        ":1000\r\n");

    EXPECT_EQ(
        Encode(Resp::DataType::Element{Resp::DataType::Integer{-42}}),
        ":-42\r\n");

    EXPECT_EQ(
        Encode(Resp::DataType::Element{
            Resp::DataType::Integer{std::numeric_limits<std::int64_t>::max()}}),
        ":9223372036854775807\r\n");

    EXPECT_EQ(
        Encode(Resp::DataType::Element{
            Resp::DataType::Integer{std::numeric_limits<std::int64_t>::min()}}),
        ":-9223372036854775808\r\n");
}

TEST(RespEncoder, EncodesBulkString)
{
    EXPECT_EQ(
        Encode(Resp::DataType::Element{Resp::DataType::BulkString{"hello"}}),
        "$5\r\nhello\r\n");

    EXPECT_EQ(
        Encode(Resp::DataType::Element{Resp::DataType::BulkString{""}}),
        "$0\r\n\r\n");

    const std::string binaryPayload("a\0b\r\nc", 6);
    const std::string expected("$6\r\na\0b\r\nc\r\n", 12);

    EXPECT_EQ(
        Encode(Resp::DataType::Element{
            Resp::DataType::BulkString{binaryPayload}}),
        expected);
}

TEST(RespEncoder, EncodesNullBulkString)
{
    EXPECT_EQ(
        Encode(Resp::DataType::Element{Resp::DataType::NullBulkString{}}),
        "$-1\r\n");
}

TEST(RespEncoder, EnforcesBulkStringLengthLimit)
{
    Resp::Limits limits;
    limits.MaxBulkSizeBytes = 3;

    EXPECT_EQ(
        Encode(Resp::DataType::Element{
            Resp::DataType::BulkString{std::string("a\0b", 3)}}, limits),
        std::string("$3\r\na\0b\r\n", 9));

    EXPECT_THROW(
        (void)Encode(Resp::DataType::Element{
            Resp::DataType::BulkString{"abcd"}}, limits),
        std::invalid_argument);

    Resp::DataType::Array array;
    array.Elements.push_back(
        Resp::DataType::Element{Resp::DataType::BulkString{"abcd"}});

    EXPECT_THROW(
        (void)Encode(Resp::DataType::Element{std::move(array)}, limits),
        std::invalid_argument);
}

TEST(RespEncoder, EnforcesArrayLengthLimit)
{
    Resp::Limits limits;
    limits.MaxArrayLength = 2;

    Resp::DataType::Array array;
    array.Elements.resize(
        2, Resp::DataType::Element{Resp::DataType::Integer{1}});

    EXPECT_EQ(
        Encode(Resp::DataType::Element{array}, limits),
        "*2\r\n:1\r\n:1\r\n");

    array.Elements.push_back(
        Resp::DataType::Element{Resp::DataType::Integer{1}});

    EXPECT_THROW(
        (void)Encode(Resp::DataType::Element{array}, limits),
        std::invalid_argument);

    Resp::DataType::Array outer;
    outer.Elements.push_back(Resp::DataType::Element{std::move(array)});

    EXPECT_THROW(
        (void)Encode(Resp::DataType::Element{std::move(outer)}, limits),
        std::invalid_argument);
}

TEST(RespEncoder, EnforcesArrayNestingDepthLimit)
{
    Resp::Limits limits;
    limits.MaxNestingDepth = 2;

    Resp::DataType::Array array;
    array.Elements.push_back(
        Resp::DataType::Element{Resp::DataType::Array{}});
    array.Elements.push_back(
        Resp::DataType::Element{Resp::DataType::Array{}});

    EXPECT_EQ(
        Encode(Resp::DataType::Element{array}, limits),
        "*2\r\n*0\r\n*0\r\n");

    Resp::DataType::Array outer;
    outer.Elements.push_back(Resp::DataType::Element{std::move(array)});

    EXPECT_THROW(
        (void)Encode(Resp::DataType::Element{std::move(outer)}, limits),
        std::invalid_argument);

    limits.MaxNestingDepth = 1;
    Resp::DataType::Array flat;
    flat.Elements.push_back(
        Resp::DataType::Element{Resp::DataType::Integer{1}});

    EXPECT_EQ(
        Encode(Resp::DataType::Element{std::move(flat)}, limits),
        "*1\r\n:1\r\n");
}

TEST(RespEncoder, EnforcesDefaultLimits)
{
    const Resp::Limits limits;

    EXPECT_THROW(
        (void)Encode(Resp::DataType::Element{
            Resp::DataType::BulkString{
                std::string(limits.MaxBulkSizeBytes + 1, 'x')}}),
        std::invalid_argument);

    Resp::DataType::Array array;
    array.Elements.resize(limits.MaxArrayLength + 1);

    EXPECT_THROW(
        (void)Encode(Resp::DataType::Element{std::move(array)}),
        std::invalid_argument);
}

TEST(RespEncoder, RejectsInvalidLimitsBeforeAppending)
{
    Resp::Limits limits;
    limits.MaxBulkSizeBytes = 0;
    std::string output = "+EXISTING\r\n";

    EXPECT_THROW(
        Resp::AppendEncoded(
            Resp::DataType::Element{Resp::DataType::BulkString{"x"}},
            output,
            limits),
        std::invalid_argument);

    EXPECT_EQ(output, "+EXISTING\r\n");
}

TEST(RespEncoder, EncodesEmptyArray)
{
    EXPECT_EQ(
        Encode(Resp::DataType::Element{Resp::DataType::Array{}}),
        "*0\r\n");
}

TEST(RespEncoder, EncodesMixedArray)
{
    Resp::DataType::Array array;
    array.Elements.push_back(
        Resp::DataType::Element{Resp::DataType::BulkString{"SET"}});
    array.Elements.push_back(
        Resp::DataType::Element{Resp::DataType::BulkString{"key"}});
    array.Elements.push_back(
        Resp::DataType::Element{Resp::DataType::Integer{42}});
    array.Elements.push_back(
        Resp::DataType::Element{Resp::DataType::NullBulkString{}});

    EXPECT_EQ(
        Encode(Resp::DataType::Element{std::move(array)}),
        "*4\r\n$3\r\nSET\r\n$3\r\nkey\r\n:42\r\n$-1\r\n");
}

TEST(RespEncoder, EncodesNestedArray)
{
    Resp::DataType::Array innerInts;
    innerInts.Elements.push_back(
        Resp::DataType::Element{Resp::DataType::Integer{1}});
    innerInts.Elements.push_back(
        Resp::DataType::Element{Resp::DataType::Integer{2}});

    Resp::DataType::Array innerStrings;
    innerStrings.Elements.push_back(
        Resp::DataType::Element{Resp::DataType::SimpleString{"OK"}});
    innerStrings.Elements.push_back(
        Resp::DataType::Element{Resp::DataType::SimpleError{"ERR"}});

    Resp::DataType::Array outer;
    outer.Elements.push_back(
        Resp::DataType::Element{std::move(innerInts)});
    outer.Elements.push_back(
        Resp::DataType::Element{std::move(innerStrings)});

    EXPECT_EQ(
        Encode(Resp::DataType::Element{std::move(outer)}),
        "*2\r\n*2\r\n:1\r\n:2\r\n*2\r\n+OK\r\n-ERR\r\n");
}

TEST(RespEncoder, AppendsToExistingOutput)
{
    std::string output = "+EXISTING\r\n";

    Resp::AppendEncoded(
        Resp::DataType::Element{Resp::DataType::SimpleString{"PONG"}},
        output);
    Resp::AppendEncoded(
        Resp::DataType::Element{Resp::DataType::Integer{7}},
        output);

    EXPECT_EQ(output, "+EXISTING\r\n+PONG\r\n:7\r\n");
}

TEST(RespEncoder, RejectsLineBreaksInSimpleStringAndSimpleError)
{
    EXPECT_THROW(
        (void)Encode(Resp::DataType::Element{
            Resp::DataType::SimpleString{"OK\r\n"}}),
        std::invalid_argument);

    EXPECT_THROW(
        (void)Encode(Resp::DataType::Element{
            Resp::DataType::SimpleString{"bad\nline"}}),
        std::invalid_argument);

    EXPECT_THROW(
        (void)Encode(Resp::DataType::Element{
            Resp::DataType::SimpleError{"ERR\rbad"}}),
        std::invalid_argument);

    EXPECT_THROW(
        (void)Encode(Resp::DataType::Element{
            Resp::DataType::SimpleError{"ERR\nbad"}}),
        std::invalid_argument);
}

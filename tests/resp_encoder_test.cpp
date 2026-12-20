#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>

#include "resp/encoder.h"

namespace
{

std::string Encode(
    const Resp::Element& element,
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
        Encode(Resp::Element{Resp::SimpleString{"OK"}}),
        "+OK\r\n");

    EXPECT_EQ(
        Encode(Resp::Element{Resp::SimpleString{""}}),
        "+\r\n");
}

TEST(RespEncoder, EncodesSimpleError)
{
    EXPECT_EQ(
        Encode(Resp::Element{
            Resp::SimpleError{"ERR unknown command"}}),
        "-ERR unknown command\r\n");

    EXPECT_EQ(
        Encode(Resp::Element{Resp::SimpleError{""}}),
        "-\r\n");
}

TEST(RespEncoder, EncodesInteger)
{
    EXPECT_EQ(
        Encode(Resp::Element{Resp::Integer{0}}),
        ":0\r\n");

    EXPECT_EQ(
        Encode(Resp::Element{Resp::Integer{1000}}),
        ":1000\r\n");

    EXPECT_EQ(
        Encode(Resp::Element{Resp::Integer{-42}}),
        ":-42\r\n");

    EXPECT_EQ(
        Encode(Resp::Element{
            Resp::Integer{std::numeric_limits<std::int64_t>::max()}}),
        ":9223372036854775807\r\n");

    EXPECT_EQ(
        Encode(Resp::Element{
            Resp::Integer{std::numeric_limits<std::int64_t>::min()}}),
        ":-9223372036854775808\r\n");
}

TEST(RespEncoder, EncodesBulkString)
{
    EXPECT_EQ(
        Encode(Resp::Element{Resp::BulkString{"hello"}}),
        "$5\r\nhello\r\n");

    EXPECT_EQ(
        Encode(Resp::Element{Resp::BulkString{""}}),
        "$0\r\n\r\n");

    const std::string binaryPayload("a\0b\r\nc", 6);
    const std::string expected("$6\r\na\0b\r\nc\r\n", 12);

    EXPECT_EQ(
        Encode(Resp::Element{
            Resp::BulkString{binaryPayload}}),
        expected);
}

TEST(RespEncoder, EncodesNullBulkString)
{
    EXPECT_EQ(
        Encode(Resp::Element{Resp::NullBulkString{}}),
        "$-1\r\n");
}

TEST(RespEncoder, EnforcesBulkStringLengthLimit)
{
    const Resp::Limits limits{Resp::Limits{}.MaxLineLengthBytes, 3};

    EXPECT_EQ(
        Encode(Resp::Element{
            Resp::BulkString{std::string("a\0b", 3)}}, limits),
        std::string("$3\r\na\0b\r\n", 9));

    EXPECT_THROW(
        (void)Encode(Resp::Element{
            Resp::BulkString{"abcd"}}, limits),
        std::invalid_argument);

    Resp::Array array;
    array.Elements.push_back(
        Resp::Element{Resp::BulkString{"abcd"}});

    EXPECT_THROW(
        (void)Encode(Resp::Element{std::move(array)}, limits),
        std::invalid_argument);
}

TEST(RespEncoder, EnforcesArrayLengthLimit)
{
    const Resp::Limits limits{
        Resp::Limits{}.MaxLineLengthBytes,
        Resp::Limits{}.MaxBulkSizeBytes,
        2};

    Resp::Array array;
    array.Elements.resize(
        2, Resp::Element{Resp::Integer{1}});

    EXPECT_EQ(
        Encode(Resp::Element{array}, limits),
        "*2\r\n:1\r\n:1\r\n");

    array.Elements.push_back(
        Resp::Element{Resp::Integer{1}});

    EXPECT_THROW(
        (void)Encode(Resp::Element{array}, limits),
        std::invalid_argument);

    Resp::Array outer;
    outer.Elements.push_back(Resp::Element{std::move(array)});

    EXPECT_THROW(
        (void)Encode(Resp::Element{std::move(outer)}, limits),
        std::invalid_argument);
}

TEST(RespEncoder, EnforcesArrayNestingDepthLimit)
{
    const Resp::Limits limits{
        Resp::Limits{}.MaxLineLengthBytes,
        Resp::Limits{}.MaxBulkSizeBytes,
        Resp::Limits{}.MaxArrayLength,
        2};

    Resp::Array array;
    array.Elements.push_back(
        Resp::Element{Resp::Array{}});
    array.Elements.push_back(
        Resp::Element{Resp::Array{}});

    EXPECT_EQ(
        Encode(Resp::Element{array}, limits),
        "*2\r\n*0\r\n*0\r\n");

    Resp::Array outer;
    outer.Elements.push_back(Resp::Element{std::move(array)});

    EXPECT_THROW(
        (void)Encode(Resp::Element{std::move(outer)}, limits),
        std::invalid_argument);

    const Resp::Limits shallowLimits{
        Resp::Limits{}.MaxLineLengthBytes,
        Resp::Limits{}.MaxBulkSizeBytes,
        Resp::Limits{}.MaxArrayLength,
        1};
    Resp::Array flat;
    flat.Elements.push_back(
        Resp::Element{Resp::Integer{1}});

    EXPECT_EQ(
        Encode(Resp::Element{std::move(flat)}, shallowLimits),
        "*1\r\n:1\r\n");
}

TEST(RespEncoder, EnforcesDefaultLimits)
{
    const Resp::Limits limits;

    EXPECT_THROW(
        (void)Encode(Resp::Element{
            Resp::BulkString{
                std::string(limits.MaxBulkSizeBytes + 1, 'x')}}),
        std::invalid_argument);

    Resp::Array array;
    array.Elements.resize(limits.MaxArrayLength + 1);

    EXPECT_THROW(
        (void)Encode(Resp::Element{std::move(array)}),
        std::invalid_argument);
}

TEST(RespEncoder, EncodesEmptyArray)
{
    EXPECT_EQ(
        Encode(Resp::Element{Resp::Array{}}),
        "*0\r\n");
}

TEST(RespEncoder, EncodesMixedArray)
{
    Resp::Array array;
    array.Elements.push_back(
        Resp::Element{Resp::BulkString{"SET"}});
    array.Elements.push_back(
        Resp::Element{Resp::BulkString{"key"}});
    array.Elements.push_back(
        Resp::Element{Resp::Integer{42}});
    array.Elements.push_back(
        Resp::Element{Resp::NullBulkString{}});

    EXPECT_EQ(
        Encode(Resp::Element{std::move(array)}),
        "*4\r\n$3\r\nSET\r\n$3\r\nkey\r\n:42\r\n$-1\r\n");
}

TEST(RespEncoder, EncodesNestedArray)
{
    Resp::Array innerInts;
    innerInts.Elements.push_back(
        Resp::Element{Resp::Integer{1}});
    innerInts.Elements.push_back(
        Resp::Element{Resp::Integer{2}});

    Resp::Array innerStrings;
    innerStrings.Elements.push_back(
        Resp::Element{Resp::SimpleString{"OK"}});
    innerStrings.Elements.push_back(
        Resp::Element{Resp::SimpleError{"ERR"}});

    Resp::Array outer;
    outer.Elements.push_back(
        Resp::Element{std::move(innerInts)});
    outer.Elements.push_back(
        Resp::Element{std::move(innerStrings)});

    EXPECT_EQ(
        Encode(Resp::Element{std::move(outer)}),
        "*2\r\n*2\r\n:1\r\n:2\r\n*2\r\n+OK\r\n-ERR\r\n");
}

TEST(RespEncoder, AppendsToExistingOutput)
{
    std::string output = "+EXISTING\r\n";

    Resp::AppendEncoded(
        Resp::Element{Resp::SimpleString{"PONG"}},
        output);
    Resp::AppendEncoded(
        Resp::Element{Resp::Integer{7}},
        output);

    EXPECT_EQ(output, "+EXISTING\r\n+PONG\r\n:7\r\n");
}

TEST(RespEncoder, RejectsLineBreaksInSimpleStringAndSimpleError)
{
    EXPECT_THROW(
        (void)Resp::SimpleString{"OK\r\n"},
        std::invalid_argument);

    EXPECT_THROW(
        (void)Resp::SimpleString{"bad\nline"},
        std::invalid_argument);

    EXPECT_THROW(
        (void)Resp::SimpleError{"ERR\rbad"},
        std::invalid_argument);

    EXPECT_THROW(
        (void)Resp::SimpleError{"ERR\nbad"},
        std::invalid_argument);
}

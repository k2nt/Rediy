#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>

#include "resp2/encoder.h"

namespace
{

using namespace std::string_literals;

void ExpectEncoding(const Resp2::Reply& reply, std::string_view expected)
{
    std::string out;
    Resp2::AppendEncoded(reply, out);
    EXPECT_EQ(out, expected);
}

}

TEST(RespEncoder, EncodesExactWireBytes)
{
    ExpectEncoding(Resp2::Reply{Resp2::SimpleString{"OK"}}, "+OK\r\n");
    ExpectEncoding(Resp2::Reply{Resp2::SimpleError{"ERR bad"}}, "-ERR bad\r\n");
    ExpectEncoding(Resp2::Reply{Resp2::BulkString{"hello"}}, "$5\r\nhello\r\n");
    ExpectEncoding(Resp2::Reply{Resp2::BulkString{""}}, "$0\r\n\r\n");
    ExpectEncoding(Resp2::Reply{Resp2::NullBulkString{}}, "$-1\r\n");
    ExpectEncoding(Resp2::Reply{Resp2::Array{}}, "*0\r\n");
}

TEST(RespEncoder, EncodesIntegerBoundaries)
{
    const struct
    {
        std::int64_t value;
        std::string_view expected;
    } cases[] =
    {
        {0, ":0\r\n"},
        {-1, ":-1\r\n"},
        {-2, ":-2\r\n"},
        {std::numeric_limits<std::int64_t>::min(), ":-9223372036854775808\r\n"},
        {std::numeric_limits<std::int64_t>::max(), ":9223372036854775807\r\n"}
    };

    for (const auto& testCase : cases)
    {
        SCOPED_TRACE(testCase.value);
        ExpectEncoding(
            Resp2::Reply{Resp2::Integer{testCase.value}},
            testCase.expected);
    }
}

TEST(RespEncoder, PreservesBinaryBulkString)
{
    ExpectEncoding(
        Resp2::Reply{Resp2::BulkString{"a\0\r\nb"s}},
        "$5\r\na\0\r\nb\r\n"s);
}

TEST(RespEncoder, EncodesNestedArrays)
{
    const Resp2::Reply nested{Resp2::Array{
        {Resp2::Reply{Resp2::BulkString{"hi"}}, Resp2::Reply{Resp2::NullBulkString{}}}
    }};
    const Resp2::Reply reply{Resp2::Array{
        {Resp2::Reply{Resp2::Integer{42}}, nested}
    }};

    ExpectEncoding(reply, "*2\r\n:42\r\n*2\r\n$2\r\nhi\r\n$-1\r\n");
}

TEST(RespEncoder, RejectsCarriageReturnAndLineFeedInLineReplies)
{
    for (const auto* value : {"a\rb", "a\nb"})
    {
        SCOPED_TRACE(::testing::PrintToString(std::string_view{value}));

        std::string out;
        EXPECT_THROW(
            Resp2::AppendEncoded(Resp2::Reply{Resp2::SimpleString{value}}, out),
            std::invalid_argument);
        EXPECT_THROW(
            Resp2::AppendEncoded(Resp2::Reply{Resp2::SimpleError{value}}, out),
            std::invalid_argument);
    }
}

TEST(RespEncoder, AppendsConsecutiveRepliesToExistingOutput)
{
    std::string out{"prefix"};

    Resp2::AppendEncoded(Resp2::Reply{Resp2::SimpleString{"OK"}}, out);
    Resp2::AppendEncoded(Resp2::Reply{Resp2::Integer{42}}, out);

    EXPECT_EQ(out, "prefix+OK\r\n:42\r\n");
}

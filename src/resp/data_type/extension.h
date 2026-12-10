#pragma once

#include "data_type.h"
#include "resp/resp_version.h"

namespace Resp::DataType
{

template<typename T>
struct RespType;

struct RespType<SimpleString>
{
    static constexpr char Prefix = '+';
    static constexpr RespVersion MinVersion = RespVersion::Resp2;
};

struct RespType<SimpleError>
{
    static constexpr char Prefix = '-';
    static constexpr RespVersion MinVersion = RespVersion::Resp2;
};

struct RespType<Integer>
{
    static constexpr char Prefix = ':';
    static constexpr RespVersion MinVersion = RespVersion::Resp2;
};

struct RespType<BulkString>
{
    static constexpr char Prefix = '$';
    static constexpr RespVersion MinVersion = RespVersion::Resp2;
};

struct RespType<NullBulkString>
{
    static constexpr char Prefix = '_';
    static constexpr RespVersion MinVersion = RespVersion::Resp2;
};

struct RespType<Aggregate>
{
    static constexpr char Prefix = '*';
    static constexpr RespVersion MinVersion = RespVersion::Resp2;
};

}

#pragma once

#include "data_type.h"
#include "resp/resp_version.h"

namespace Resp
{

template<typename T>
struct RespType;

template<>
struct RespType<SimpleString>
{
    static constexpr char Prefix = '+';
    static constexpr RespVersion MinVersion = RespVersion::Resp2;
};

template<>
struct RespType<SimpleError>
{
    static constexpr char Prefix = '-';
    static constexpr RespVersion MinVersion = RespVersion::Resp2;
};

template<>
struct RespType<Integer>
{
    static constexpr char Prefix = ':';
    static constexpr RespVersion MinVersion = RespVersion::Resp2;
};

template<>
struct RespType<BulkString>
{
    static constexpr char Prefix = '$';
    static constexpr RespVersion MinVersion = RespVersion::Resp2;
};

template<>
struct RespType<NullBulkString>
{
    static constexpr char Prefix = '_';
    static constexpr RespVersion MinVersion = RespVersion::Resp2;
};

template<>
struct RespType<Array>
{
    static constexpr char Prefix = '*';
    static constexpr RespVersion MinVersion = RespVersion::Resp2;
};

}

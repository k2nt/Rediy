#include <gtest/gtest.h>

#include <arpa/inet.h>
#include <cerrno>
#include <cstdint>
#include <netinet/in.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <sys/socket.h>
#include <system_error>

#include "logging/logger.h"
#include "net/constant/constant.h"
#include "net/unique_fd.h"
#include "net/socket_error.h"
#include "net/tcp_server.h"
#include "net/tcp_server_config.h"

namespace
{

struct BoundListener
{
    Net::UniqueFd socket;
    std::uint16_t port;
};

BoundListener BindLoopbackListener()
{
    const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    EXPECT_NE(fd, -1);

    Net::UniqueFd listener{fd};

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(0);
    const int parseResult = ::inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    EXPECT_EQ(parseResult, 1);

    const int bindResult = ::bind(
        listener.Get(),
        reinterpret_cast<const sockaddr*>(&addr),
        sizeof(addr));
    EXPECT_EQ(bindResult, 0);

    const int listenResult = ::listen(listener.Get(), 1);
    EXPECT_EQ(listenResult, 0);

    sockaddr_in boundAddr{};
    socklen_t boundLen = sizeof(boundAddr);
    const int nameResult = ::getsockname(
        listener.Get(),
        reinterpret_cast<sockaddr*>(&boundAddr),
        &boundLen);
    EXPECT_EQ(nameResult, 0);

    return BoundListener{std::move(listener), ntohs(boundAddr.sin_port)};
}

}

TEST(TcpServerConfig, AcceptsDefaultConfig)
{
    EXPECT_NO_THROW((Net::TcpServerConfig{}));
}

TEST(TcpServerConfig, AcceptsMaxReadBufferSize)
{
    EXPECT_NO_THROW((Net::TcpServerConfig{
        "127.0.0.1",
        6769,
        16,
        Net::Constant::MAX_BUFFER_SIZE_BYTES}));
}

TEST(TcpServerConfig, ThrowsOnZeroReadBufferSize)
{
    EXPECT_THROW((Net::TcpServerConfig{"127.0.0.1", 6769, 16, 0}),
        std::invalid_argument);
}

TEST(TcpServerConfig, ThrowsOnReadBufferSizeExceedingMax)
{
    EXPECT_THROW(
        (Net::TcpServerConfig{
            "127.0.0.1",
            6769,
            16,
            Net::Constant::MAX_BUFFER_SIZE_BYTES + 1}),
        std::invalid_argument);
}

TEST(AcceptErrorClassification, ClassifiesTransientErrorsAsRetry)
{
    for (const int err : {EINTR, ECONNABORTED})
    {
        SCOPED_TRACE(err);
        EXPECT_EQ(
            Net::ClassifyAcceptError(err),
            Net::AcceptErrorAction::Retry);
    }

#ifdef EPROTO
    EXPECT_EQ(
        Net::ClassifyAcceptError(EPROTO),
        Net::AcceptErrorAction::Retry);
#endif
}

TEST(AcceptErrorClassification, ClassifiesResourceErrorsAsBackoff)
{
    for (const int err : {EMFILE, ENFILE, ENOBUFS, ENOMEM})
    {
        SCOPED_TRACE(err);
        EXPECT_EQ(
            Net::ClassifyAcceptError(err),
            Net::AcceptErrorAction::Backoff);
    }
}

TEST(AcceptErrorClassification, ClassifiesOtherErrorsAsFatal)
{
    for (const int err : {
             EBADF,
             EFAULT,
             EINVAL,
             ENOTSOCK,
             EOPNOTSUPP,
             EWOULDBLOCK})
    {
        SCOPED_TRACE(err);
        EXPECT_EQ(
            Net::ClassifyAcceptError(err),
            Net::AcceptErrorAction::Fatal);
    }
}

TEST(TcpServerConfig, ThrowsOnEmptyAddress)
{
    EXPECT_THROW((Net::TcpServerConfig{"", 0}), std::invalid_argument);
}

TEST(TcpServerConfig, ThrowsOnAddressTooLong)
{
    EXPECT_THROW(
        (Net::TcpServerConfig{std::string(INET_ADDRSTRLEN, '1'), 0}),
        std::invalid_argument);
}

TEST(TcpServerConfig, ThrowsOnAddressWithNullByte)
{
    EXPECT_THROW(
        (Net::TcpServerConfig{std::string("127.0.0.1\0", 10), 0}),
        std::invalid_argument);
}

TEST(TcpServerConfig, ThrowsOnInvalidIpv4Address)
{
    const std::string invalidAddresses[] = {
        "not-an-ip",
        "999.0.0.1",
        "::1"
    };

    for (const auto& address : invalidAddresses)
    {
        SCOPED_TRACE(address);
        EXPECT_THROW((Net::TcpServerConfig{address, 0}), std::invalid_argument);
    }
}

TEST(TcpServer, ThrowsOnPortAlreadyInUse)
{
    const BoundListener existing = BindLoopbackListener();

    std::ostringstream output;
    Logging::Logger logger{output, false};

    const Net::TcpServerConfig config{"127.0.0.1", existing.port};

    Net::TcpServer server{logger, config};

    try
    {
        server.Run();
        FAIL() << "Expected std::system_error for port already in use";
    }
    catch (const std::system_error& ex)
    {
        EXPECT_EQ(ex.code().value(), EADDRINUSE);
    }
}

TEST(TcpServer, ThrowsOnUnassignableAddress)
{
    std::ostringstream output;
    Logging::Logger logger{output, false};

    const Net::TcpServerConfig config{"203.0.113.1", 0};

    Net::TcpServer server{logger, config};

    try
    {
        server.Run();
        FAIL() << "Expected std::system_error for unassignable address";
    }
    catch (const std::system_error& ex)
    {
        EXPECT_EQ(ex.code().value(), EADDRNOTAVAIL);
    }
}

TEST(TcpServerConfig, ThrowsOnNonPositiveMaxConnections)
{
    for (const int maxConnections : {0, -1})
    {
        SCOPED_TRACE(maxConnections);
        EXPECT_THROW(
            (Net::TcpServerConfig{"127.0.0.1", 0, maxConnections}),
            std::invalid_argument);
    }
}

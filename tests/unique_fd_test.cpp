#include <gtest/gtest.h>

#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#include <utility>

#include "net/fd/unique_fd.h"

namespace
{

bool IsDescriptorOpen(int fd)
{
    const int flags = ::fcntl(fd, F_GETFD);
    return flags != -1;
}

std::pair<int, int> CreatePipePair()
{
    int fds[2]{-1, -1};
    const int pipeResult = ::pipe(fds);
    EXPECT_EQ(pipeResult, 0);
    return {fds[0], fds[1]};
}

}

TEST(UniqueFd, EmptyConstruction)
{
    Net::Fd::UniqueFd fd{-1};
    EXPECT_EQ(fd.Get(), -1);
}

TEST(UniqueFd, ClosesDescriptorOnDestruction)
{
    const auto [readRaw, writeRaw] = CreatePipePair();
    Net::Fd::UniqueFd writeFd{writeRaw};

    {
        Net::Fd::UniqueFd readFd{readRaw};
        EXPECT_EQ(readFd.Get(), readRaw);
        EXPECT_TRUE(IsDescriptorOpen(readRaw));
    }

    errno = 0;
    EXPECT_FALSE(IsDescriptorOpen(readRaw));
    EXPECT_EQ(errno, EBADF);
}

TEST(UniqueFd, MoveConstructorTransfersOwnership)
{
    const auto [readRaw, writeRaw] = CreatePipePair();
    Net::Fd::UniqueFd writeFd{writeRaw};

    {
        Net::Fd::UniqueFd source{readRaw};
        Net::Fd::UniqueFd destination{std::move(source)};

        EXPECT_EQ(source.Get(), -1);
        EXPECT_EQ(destination.Get(), readRaw);
        EXPECT_TRUE(IsDescriptorOpen(readRaw));
    }

    EXPECT_FALSE(IsDescriptorOpen(readRaw));
}

TEST(UniqueFd, MoveAssignmentClosesPreviousAndTransfers)
{
    const auto [firstRaw, secondRaw] = CreatePipePair();

    {
        Net::Fd::UniqueFd first{firstRaw};
        Net::Fd::UniqueFd second{secondRaw};

        first = std::move(second);

        EXPECT_EQ(second.Get(), -1);
        EXPECT_EQ(first.Get(), secondRaw);
        EXPECT_FALSE(IsDescriptorOpen(firstRaw));
        EXPECT_TRUE(IsDescriptorOpen(secondRaw));
    }

    EXPECT_FALSE(IsDescriptorOpen(secondRaw));
}

TEST(UniqueFd, SelfMoveAssignmentKeepsDescriptorOpen)
{
    const auto [readRaw, writeRaw] = CreatePipePair();
    Net::Fd::UniqueFd writeFd{writeRaw};
    Net::Fd::UniqueFd readFd{readRaw};

    Net::Fd::UniqueFd& alias = readFd;
    readFd = std::move(alias);

    EXPECT_EQ(readFd.Get(), readRaw);
    EXPECT_TRUE(IsDescriptorOpen(readRaw));
}

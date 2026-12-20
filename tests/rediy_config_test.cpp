#include <gtest/gtest.h>

#include <stdexcept>

#include "config/config.h"
#include "logging/log_config.h"
#include "net/constant/constant.h"
#include "resp/constant/constant.h"
#include "resp/resp_config.h"

TEST(RespLimits, AcceptsDefaultAndUpperBoundLimits)
{
    EXPECT_NO_THROW((Resp::Limits{}));

    EXPECT_NO_THROW((Resp::Limits{
        Resp::Constant::MAX_LINE_LENGTH_BYTES,
        Resp::Constant::MAX_BULK_LENGTH_BYTES,
        Resp::Constant::MAX_ARRAY_LENGTH,
        Resp::Constant::MAX_NESTING_DEPTH}));
}

TEST(RespLimits, RejectsZeroOrExcessiveLimits)
{
    const auto defaultLineLength = Resp::Limits{}.MaxLineLengthBytes;
    const auto defaultBulkSize = Resp::Limits{}.MaxBulkSizeBytes;
    const auto defaultArrayLength = Resp::Limits{}.MaxArrayLength;

    EXPECT_THROW((Resp::Limits{0}), std::invalid_argument);
    EXPECT_THROW(
        (Resp::Limits{Resp::Constant::MAX_LINE_LENGTH_BYTES + 1}),
        std::invalid_argument);
    EXPECT_THROW(
        (Resp::Limits{defaultLineLength, 0}),
        std::invalid_argument);
    EXPECT_THROW(
        (Resp::Limits{
            defaultLineLength,
            Resp::Constant::MAX_BULK_LENGTH_BYTES + 1}),
        std::invalid_argument);
    EXPECT_THROW(
        (Resp::Limits{defaultLineLength, defaultBulkSize, 0}),
        std::invalid_argument);
    EXPECT_THROW(
        (Resp::Limits{
            defaultLineLength,
            defaultBulkSize,
            Resp::Constant::MAX_ARRAY_LENGTH + 1}),
        std::invalid_argument);
    EXPECT_THROW(
        (Resp::Limits{
            defaultLineLength,
            defaultBulkSize,
            defaultArrayLength,
            0}),
        std::invalid_argument);
    EXPECT_THROW(
        (Resp::Limits{
            defaultLineLength,
            defaultBulkSize,
            defaultArrayLength,
            Resp::Constant::MAX_NESTING_DEPTH + 1}),
        std::invalid_argument);
}

TEST(LogConfig, ValidatesOnConstruction)
{
    EXPECT_NO_THROW((Logging::LogConfig{}));
    EXPECT_THROW(
        (Logging::LogConfig{static_cast<Logging::LogLevel>(99)}),
        std::invalid_argument);
}

TEST(RediyConfig, ConstructsWithDefaultSubConfigs)
{
    EXPECT_NO_THROW((Config::RediyConfig{}));
}

#include <gtest/gtest.h>

#include <stdexcept>

#include "config/rediy_config.h"
#include "logging/log_config.h"
#include "net/constant/constant.h"
#include "resp/constant/constant.h"
#include "resp/resp_config.h"

TEST(RespLimits, AcceptsDefaultAndUpperBoundLimits)
{
    const Resp::Limits defaults{};
    EXPECT_NO_THROW(Resp::ValidateLimits(defaults));

    Resp::Limits maxLimits{};
    maxLimits.MaxLineLengthBytes = Resp::Constant::MAX_LINE_LENGTH_BYTES;
    maxLimits.MaxBulkSizeBytes = Resp::Constant::MAX_BULK_LENGTH_BYTES;
    maxLimits.MaxArrayLength = Resp::Constant::MAX_ARRAY_LENGTH;
    maxLimits.MaxNestingDepth = Resp::Constant::MAX_NESTING_DEPTH;
    EXPECT_NO_THROW(Resp::ValidateLimits(maxLimits));
}

TEST(RespLimits, RejectsZeroOrExcessiveLimits)
{
    {
        Resp::Limits limits{};
        limits.MaxLineLengthBytes = 0;
        EXPECT_THROW(Resp::ValidateLimits(limits), std::invalid_argument);
    }

    {
        Resp::Limits limits{};
        limits.MaxLineLengthBytes = Resp::Constant::MAX_LINE_LENGTH_BYTES + 1;
        EXPECT_THROW(Resp::ValidateLimits(limits), std::invalid_argument);
    }

    {
        Resp::Limits limits{};
        limits.MaxBulkSizeBytes = 0;
        EXPECT_THROW(Resp::ValidateLimits(limits), std::invalid_argument);
    }

    {
        Resp::Limits limits{};
        limits.MaxBulkSizeBytes = Resp::Constant::MAX_BULK_LENGTH_BYTES + 1;
        EXPECT_THROW(Resp::ValidateLimits(limits), std::invalid_argument);
    }

    {
        Resp::Limits limits{};
        limits.MaxArrayLength = 0;
        EXPECT_THROW(Resp::ValidateLimits(limits), std::invalid_argument);
    }

    {
        Resp::Limits limits{};
        limits.MaxArrayLength = Resp::Constant::MAX_ARRAY_LENGTH + 1;
        EXPECT_THROW(Resp::ValidateLimits(limits), std::invalid_argument);
    }

    {
        Resp::Limits limits{};
        limits.MaxNestingDepth = 0;
        EXPECT_THROW(Resp::ValidateLimits(limits), std::invalid_argument);
    }

    {
        Resp::Limits limits{};
        limits.MaxNestingDepth = Resp::Constant::MAX_NESTING_DEPTH + 1;
        EXPECT_THROW(Resp::ValidateLimits(limits), std::invalid_argument);
    }
}

TEST(LogConfig, AcceptsDefaultAndRejectsInvalidLevel)
{
    const Logging::LogConfig defaults{};
    EXPECT_NO_THROW(Logging::ValidateLogConfig(defaults));

    Logging::LogConfig invalid{};
    invalid.MinLevel = static_cast<Logging::LogLevel>(99);
    EXPECT_THROW(Logging::ValidateLogConfig(invalid), std::invalid_argument);
}

TEST(RediyConfig, ValidatesAllSubConfigs)
{
    const Config::RediyConfig defaults{};
    EXPECT_NO_THROW(defaults.Validate());

    {
        Config::RediyConfig badNet{};
        badNet.Server.ReadBufferSizeBytes = Net::Constant::MAX_BUFFER_SIZE_BYTES + 1;
        EXPECT_THROW(badNet.Validate(), std::invalid_argument);
    }

    {
        Config::RediyConfig badResp{};
        badResp.DataLimits.MaxBulkSizeBytes = 0;
        EXPECT_THROW(badResp.Validate(), std::invalid_argument);
    }

    {
        Config::RediyConfig badLog{};
        badLog.Log.MinLevel = static_cast<Logging::LogLevel>(99);
        EXPECT_THROW(badLog.Validate(), std::invalid_argument);
    }
}

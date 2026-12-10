#include "rediy_config.h"

namespace Config
{

void RediyConfig::Validate() const
{
    Net::ValidateTcpServerConfig(this->Server);
    Resp::ValidateLimits(this->DataLimits);
    Logging::ValidateLogConfig(this->Log);
}

}

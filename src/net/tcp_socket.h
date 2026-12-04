#pragma once

#include "unique_fd.h"

namespace Net
{

UniqueFd CreateTcpListenerSocket();

void EnableAddressReuse(UniqueFd& socket);

}

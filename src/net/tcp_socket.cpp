#include <system_error>
#include <sys/socket.h>

#include "unique_fd.h"

namespace Net
{

UniqueFd CreateTcpListenerSocket()
{
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1)
    {
        throw std::system_error(
            errno, 
            std::generic_category(), 
            "Failed to create socket");
    }

    return UniqueFd(fd);
}

void EnableAddressReuse(UniqueFd& socket)
{
    int enabled = 1;
    
    int optResult = ::setsockopt(
        socket.Get(), 
        SOL_SOCKET, 
        SO_REUSEADDR, 
        &enabled, 
        sizeof(enabled));

    if (optResult == -1)
    {
        throw std::system_error(
            errno, 
            std::generic_category(), 
            "Failed to set socket options");
    }
}

}

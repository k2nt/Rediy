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
            "Failed to create TCP listener socket");
    }

    return UniqueFd(fd);
}

}

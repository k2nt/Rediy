#include <arpa/inet.h>
#include <cerrno>
#include <format>
#include <netinet/in.h>
#include <stdexcept>
#include <string>
#include <system_error>

#include "tcp_server_config.h"
#include "net/constant/constant.h"

namespace Net
{

void ValidateTcpServerConfig(const TcpServerConfig& config)
{
    if (config.Address.empty())
    {
        throw std::invalid_argument("Address cannot be empty");
    }

    if (config.Address.size() >= INET_ADDRSTRLEN)
    {
        throw std::invalid_argument("Address is too long");
    }

    if (config.Address.find('\0') != std::string::npos)
    {
        throw std::invalid_argument("Address contains a null byte");
    }

    in_addr parsedAddr{};
    const int addrParsed = ::inet_pton(
        AF_INET,
        config.Address.c_str(),
        &parsedAddr);

    if (addrParsed == 0)
    {
        throw std::invalid_argument(
            std::format("Invalid IPv4 address: {}", config.Address));
    }

    if (addrParsed == -1)
    {
        throw std::system_error(
            errno,
            std::generic_category(),
            "inet_pton");
    }

    if (config.MaxConnections <= 0)
    {
        throw std::invalid_argument("Max connections must be positive");
    }

    if (config.ReadBufferSizeBytes == 0)
    {
        throw std::invalid_argument("Buffer size must be greater than zero");
    }

    if (config.ReadBufferSizeBytes > Constant::MAX_BUFFER_SIZE_BYTES)
    {
        throw std::invalid_argument(
            "Buffer size exceeds the maximum buffer size");
    }
}

}

#include <arpa/inet.h>
#include <cerrno>
#include <format>
#include <netinet/in.h>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

#include "tcp_server_config.h"
#include "net/constant/constant.h"

namespace Net
{

TcpServerConfig::TcpServerConfig(
    std::string address,
    std::uint16_t port,
    int maxConnections,
    std::size_t readBufferSizeBytes,
    bool reuseAddress)
    : Address(std::move(address)),
      Port(port),
      MaxConnections(maxConnections),
      ReadBufferSizeBytes(readBufferSizeBytes),
      ReuseAddress(reuseAddress)
{
    this->validate();
}

void TcpServerConfig::validate() const
{
    if (this->Address.empty())
    {
        throw std::invalid_argument("Address cannot be empty");
    }

    if (this->Address.size() >= INET_ADDRSTRLEN)
    {
        throw std::invalid_argument("Address is too long");
    }

    if (this->Address.find('\0') != std::string::npos)
    {
        throw std::invalid_argument("Address contains a null byte");
    }

    in_addr parsedAddr{};
    const int addrParsed = ::inet_pton(
        AF_INET,
        this->Address.c_str(),
        &parsedAddr);

    if (addrParsed == 0)
    {
        throw std::invalid_argument(
            std::format("Invalid IPv4 address: {}", this->Address));
    }

    if (addrParsed == -1)
    {
        throw std::system_error(
            errno,
            std::generic_category(),
            "inet_pton");
    }

    if (this->MaxConnections <= 0)
    {
        throw std::invalid_argument("Max connections must be positive");
    }

    if (this->ReadBufferSizeBytes == 0)
    {
        throw std::invalid_argument("Buffer size must be greater than zero");
    }

    if (this->ReadBufferSizeBytes > Constant::MAX_BUFFER_SIZE_BYTES)
    {
        throw std::invalid_argument(
            "Buffer size exceeds the maximum buffer size");
    }
}

}

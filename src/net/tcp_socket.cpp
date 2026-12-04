#include <format>
#include <system_error>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include "tcp_socket.h"
#include "unique_fd.h"

namespace Net
{

[[nodiscard]] UniqueFd CreateTcpListenerSocket()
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
    const int enabled = 1;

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

void BindAddressToSocket(
    UniqueFd& socket,
    const std::string& address,
    const std::uint16_t port)
{
    if (address.empty())
    {
        throw std::invalid_argument("Address cannot be empty");
    }

    if (address.size() >= INET_ADDRSTRLEN)
    {
        throw std::invalid_argument("Address is too long");
    }

    if (address.find('\0') != std::string::npos)
    {
        throw std::invalid_argument("Address contains a null byte");
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    const int addrParsed = ::inet_pton(
        AF_INET,
        address.c_str(),
        &addr.sin_addr);

    if (addrParsed == 0)
    {
        throw std::invalid_argument(std::format("Invalid IPv4 address: {}", address));
    }
    
    if (addrParsed == -1)
    {
        throw std::system_error(errno, std::generic_category(), "inet_pton");
    }

    const int bindResult = ::bind(
        socket.Get(),
        reinterpret_cast<const sockaddr*>(&addr),
        sizeof(addr));

    if (bindResult == -1)
    {
        throw std::system_error(errno, std::generic_category(), "Failed to bind socket");
    }
}

void ListenOnSocket(
    UniqueFd& socket,
    const int backlog)
{
    if (backlog <= 0)
    {
        throw std::invalid_argument("Backlog must be positive");
    }

    const int listenResult = ::listen(socket.Get(), backlog);
    if (listenResult == -1)
    {
        throw std::system_error(errno, std::generic_category(), "Failed to listen on socket");
    }
}

[[nodiscard]] UniqueFd AcceptConnection(UniqueFd& socket)
{
    const int clientFd = ::accept(socket.Get(), nullptr, nullptr);
    if (clientFd == -1)
    {
        throw std::system_error(
            errno, 
            std::generic_category(), 
            "Failed to accept connection");
    }

    return UniqueFd(clientFd);
}

[[nodiscard]] std::vector<char> ReadFromSocket(UniqueFd& socket, std::size_t maxBytes)
{
    if (maxBytes > Net::Default::MAX_BUFFER_SIZE_BYTES)
    {
        throw std::invalid_argument("maxBytes exceeds the maximum buffer size");
    }

    std::vector<char> buffer(maxBytes);

    const ssize_t bytesRead = ::recv(
        socket.Get(), 
        buffer.data(), 
        buffer.size(), 
        0);

    if (bytesRead == -1)
    {
        throw std::system_error(
            errno, 
            std::generic_category(), 
            "Failed to read from socket");
    }

    buffer.resize(bytesRead);
    return buffer;
}

std::size_t ReplyClient(UniqueFd& socket, std::span<const char> reply)
{
    const ssize_t bytesSent = ::send(
        socket.Get(),
        reply.data(),
        reply.size(),
        0);

    if (bytesSent == -1)
    {
        throw std::system_error(
            errno,
            std::generic_category(),
            "Failed to send reply to client");
    }

    return static_cast<std::size_t>(bytesSent);
}

void CloseSocket(UniqueFd& socket)
{
    const int closeResult = ::close(socket.Get());
    if (closeResult == -1)
    {
        throw std::system_error(
            errno, 
            std::generic_category(), 
            "Failed to close socket");
    }
}

}

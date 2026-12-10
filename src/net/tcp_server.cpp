#include <cerrno>
#include <chrono>
#include <format>
#include <thread>
#include <utility>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include "socket_error.h"
#include "tcp_server.h"

namespace Net
{

TcpServer::TcpServer(Logging::Logger& logger, TcpServerConfig config)
    : m_logger(logger), 
      m_config(std::move(config)),
      m_socket(TcpServer::createListenerSocket()) 
{
    this->configureAddressReuse();
}

void TcpServer::Run()
{
    ValidateTcpServerConfig(this->m_config);

    this->bindSocketToAddress();

    this->listenOnSocket();
    
    this->m_logger.LogInfo(std::format(
        "Server is live on {}:{} [fd={}]",
        this->m_config.Address,
        this->m_config.Port,
        this->m_socket.Get()));

    for (;;)
    {
        UniqueFd clientSocket = this->acceptConnection();

        this->m_logger.LogDebug(
            std::format(
                "[TcpServer::Run] Client connected [fd={}]", 
                clientSocket.Get()));

        try
        {
            this->handleClient(clientSocket);
        }
        catch (const std::system_error& ex)
        {
            this->m_logger.LogWarning(
                std::format(
                    "Client error: {} [fd={}]", 
                    ex.what(), 
                    clientSocket.Get()));
        }
    }
}

UniqueFd TcpServer::createListenerSocket()
{
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);

    // Throw on all error signals
    if (fd == -1)
    {
        throw std::system_error(
            errno, 
            std::generic_category(), 
            "Failed to create socket");
    }

    return UniqueFd(fd);
}

void TcpServer::configureAddressReuse()
{
    const int enabled = this->m_config.ReuseAddress;

    int optResult = ::setsockopt(
        this->m_socket.Get(), 
        SOL_SOCKET, 
        SO_REUSEADDR, 
        &enabled, 
        sizeof(enabled));

    // Throw on all error signals
    if (optResult == -1)
    {
        throw std::system_error(
            errno, 
            std::generic_category(), 
            "Failed to set socket options");
    }
}

void TcpServer::bindSocketToAddress()
{
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(this->m_config.Port);

    const int addrParsed = ::inet_pton(
        AF_INET,
        this->m_config.Address.c_str(),
        &addr.sin_addr);

    if (addrParsed == 0)
    {
        throw std::invalid_argument(
            std::format("Invalid IPv4 address: {}", this->m_config.Address));
    }

    if (addrParsed == -1)
    {
        throw std::system_error(errno, std::generic_category(), "inet_pton");
    }

    const int bindResult = ::bind(
        this->m_socket.Get(),
        reinterpret_cast<const sockaddr*>(&addr),
        sizeof(addr));

    // Throw on all error signals
    if (bindResult == -1)
    {
        throw std::system_error(
            errno,
            std::generic_category(),
            "Failed to bind socket");
    }
}

void TcpServer::listenOnSocket()
{
    const int listenResult = ::listen(
        this->m_socket.Get(),
        this->m_config.MaxConnections);

    // Throw on all error signals
    if (listenResult == -1)
    {
        throw std::system_error(
            errno,
            std::generic_category(),
            "Failed to listen on socket");
    }
}

UniqueFd TcpServer::acceptConnection()
{
    int clientFd = -1;

    while (true)
    {
        clientFd = ::accept(this->m_socket.Get(), nullptr, nullptr);
        if (clientFd == -1)
        {
            const int err = errno;

            switch (ClassifyAcceptError(err))
            {
                case AcceptErrorAction::Retry:
                    this->m_logger.LogDebug(std::format(
                        "Transient accept error ({}); Retrying",
                        std::generic_category().message(err)));
                    continue;

                case AcceptErrorAction::Backoff:
                    this->m_logger.LogWarning(std::format(
                        "Accept resource limit reached ({}); Backing off",
                        std::generic_category().message(err)));
                    std::this_thread::sleep_for(std::chrono::milliseconds{100});
                    continue;

                // EBADF, EFAULT, EINVAL, ENOTSOCK, EOPNOTSUPP, EWOULDBLOCK
                case AcceptErrorAction::Fatal:
                    throw std::system_error(
                        err,
                        std::generic_category(),
                        "Failed to accept connection");
            }
        }

        break;
    }

    return UniqueFd(clientFd);
}

std::vector<char> TcpServer::readFromSocket(
    const UniqueFd& clientSocket,
    std::size_t maxBytes)
{
    std::vector<char> buffer(maxBytes);

    while (true)
    {
        const ssize_t bytesRead = ::recv(
            clientSocket.Get(), 
            buffer.data(), 
            buffer.size(), 
            0);

        if (bytesRead == -1)
        {
            if (errno == EINTR)
            {
                this->m_logger.LogDebug("Buffer read interrupted by signal; Retrying");
                continue;
            }

            throw std::system_error(
                errno, 
                std::generic_category(), 
                "Failed to read from socket");
        }

        buffer.resize(static_cast<std::size_t>(bytesRead));
        break;
    }

    return buffer;
}

std::size_t TcpServer::replyClient(
    const UniqueFd& clientSocket, 
    std::span<const char> reply)
{
    std::size_t totalSent = 0;

    while (!reply.empty())
    {
        const ssize_t bytesSent = ::send(
            clientSocket.Get(),
            reply.data(),
            reply.size(),
            0);

        if (bytesSent == -1)
        {
            const int err = errno;

            if (err == EINTR)
            {
                this->m_logger.LogDebug("Send interrupted by signal; Retrying");
                continue;
            }

            throw std::system_error(
                err,
                std::generic_category(),
                "Failed to send reply to client");
        }

        if (bytesSent == 0)
        {
            throw std::system_error(
                EPIPE,
                std::generic_category(),
                "Failed to send reply to client");
        }

        const auto sent = static_cast<std::size_t>(bytesSent);
        totalSent += sent;
        reply = reply.subspan(sent);
    }

    return totalSent;
}

void TcpServer::handleClient(const UniqueFd& clientSocket)
{
    while (true)
    {
        std::vector<char> clientData = this->readFromSocket(
            clientSocket, 
            this->m_config.ReadBufferSizeBytes);

        this->m_logger.LogDebug(
            std::format(
                "[TcpServer::handleClient] Read {} bytes from client [fd={}]", 
                clientData.size(),
                clientSocket.Get()));

        if (clientData.empty())
        {
            this->m_logger.LogDebug(
                std::format(
                    "[TcpServer::handleClient] Client disconnected [fd={}]", 
                    clientSocket.Get()));

            break;
        }

        constexpr std::string_view response = "+PONG\r\n";
        const std::size_t bytesSent = this->replyClient(clientSocket, response);
        
        this->m_logger.LogDebug(
            std::format(
                "[TcpServer::handleClient] Sent {} bytes to client [fd={}]", 
                bytesSent,
                clientSocket.Get()));
    }
}

}
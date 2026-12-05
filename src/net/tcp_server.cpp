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
    this->bindSocketToAddress();

    this->listenOnSocket();
    
    m_logger.LogInfo(std::format(
        "Server is live on {}:{} [fd={}]",
        m_config.address,
        m_config.port,
        m_socket.Get()));

    for (;;)
    {
        Fd::UniqueFd clientSocket = this->acceptConnection();

        m_logger.LogDebug(
            std::format(
                "[TcpServer::Run] Client connected [fd={}]", 
                clientSocket.Get()));

        try
        {
            this->handleClient(clientSocket);
        }
        catch (const std::system_error& ex)
        {
            m_logger.LogWarning(
                std::format(
                    "Client error: {} [fd={}]", 
                    ex.what(), 
                    clientSocket.Get()));
        }
    }
}

Fd::UniqueFd TcpServer::createListenerSocket()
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

    return Fd::UniqueFd(fd);
}

void TcpServer::configureAddressReuse()
{
    const int enabled = m_config.reuseAddress;

    int optResult = ::setsockopt(
        m_socket.Get(), 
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
    if (m_config.address.empty())
    {
        throw std::invalid_argument("Address cannot be empty");
    }

    if (m_config.address.size() >= INET_ADDRSTRLEN)
    {
        throw std::invalid_argument("Address is too long");
    }

    if (m_config.address.find('\0') != std::string::npos)
    {
        throw std::invalid_argument("Address contains a null byte");
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(m_config.port);

    const int addrParsed = ::inet_pton(
        AF_INET,
        m_config.address.c_str(),
        &addr.sin_addr);

    if (addrParsed == 0)
    {
        throw std::invalid_argument(std::format("Invalid IPv4 address: {}", m_config.address));
    }
    
    if (addrParsed == -1)
    {
        throw std::system_error(errno, std::generic_category(), "inet_pton");
    }

    const int bindResult = ::bind(
        m_socket.Get(),
        reinterpret_cast<const sockaddr*>(&addr),
        sizeof(addr));

    // Throw on all error signals
    if (bindResult == -1)
    {
        throw std::system_error(errno, std::generic_category(), "Failed to bind socket");
    }
}

void TcpServer::listenOnSocket()
{
    if (m_config.maxConnections <= 0)
    {
        throw std::invalid_argument("Max connections must be positive");
    }

    const int listenResult = ::listen(m_socket.Get(), m_config.maxConnections);

    // Throw on all error signals
    if (listenResult == -1)
    {
        throw std::system_error(errno, std::generic_category(), "Failed to listen on socket");
    }
}

Fd::UniqueFd TcpServer::acceptConnection()
{
    int clientFd = -1;

    while (true)
    {
        clientFd = ::accept(m_socket.Get(), nullptr, nullptr);
        if (clientFd == -1)
        {
            const int err = errno;

            switch (err)
            {
                case EINTR:
                    m_logger.LogDebug("Accept interrupted by signal; Retrying");
                    continue;

                case ECONNABORTED:
                    m_logger.LogDebug("Client aborted before accept; Retrying");
                    continue;

                case EMFILE:
                case ENFILE:
                case ENOBUFS:
                case ENOMEM:
                    m_logger.LogWarning("Accept resource limit reached; Backing off");
                    std::this_thread::sleep_for(std::chrono::milliseconds{100});
                    continue;

                // EBADF, EFAULT, EINVAL, ENOTSOCK, EOPNOTSUPP, EWOULDBLOCK
                default:
                    throw std::system_error(
                        err,
                        std::generic_category(),
                        "Failed to accept connection");
            }
        }

        break;
    }

    return Fd::UniqueFd(clientFd);
}

std::vector<char> TcpServer::readFromSocket(const Fd::UniqueFd& clientSocket, std::size_t maxBytes)
{
    if (maxBytes == 0)
    {
        throw std::invalid_argument("Buffer size must be greater than zero");
    }

    if (maxBytes > Net::Default::MAX_BUFFER_SIZE_BYTES)
    {
        throw std::invalid_argument("Buffer size exceeds the maximum buffer size");
    }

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
                m_logger.LogDebug("Buffer read interrupted by signal; Retrying");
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
    const Fd::UniqueFd& clientSocket, 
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
                m_logger.LogDebug("Send interrupted by signal; Retrying");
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

void TcpServer::handleClient(const Fd::UniqueFd& clientSocket)
{
    while (true)
    {
        std::vector<char> clientData = this->readFromSocket(
            clientSocket, 
            m_config.readBufferSizeBytes);

        m_logger.LogDebug(
            std::format(
                "[TcpServer::handleClient] Read {} bytes from client [fd={}]", 
                clientData.size(),
                clientSocket.Get()));

        if (clientData.empty())
        {
            m_logger.LogDebug(
                std::format(
                    "[TcpServer::handleClient] Client disconnected [fd={}]", 
                    clientSocket.Get()));

            break;
        }

        constexpr std::string_view response = "+PONG\r\n";
        const std::size_t bytesSent = this->replyClient(clientSocket, response);
        
        m_logger.LogDebug(
            std::format(
                "[TcpServer::handleClient] Sent {} bytes to client [fd={}]", 
                bytesSent,
                clientSocket.Get()));
    }
}

}
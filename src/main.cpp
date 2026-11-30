#include <cstdint>
#include <format>
#include <iostream>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include "logging/logging.h"

constexpr int MAX_PENDING_CONNECTIONS = 16;
constexpr std::uint16_t SERVER_PORT = 5123;
constexpr std::uint16_t BUFFER_SIZE = 1024;

int main()
{
    Logging::Logger logger{std::cout};

    // Create listening socket
    const int listenerFd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listenerFd == -1)
    {
        logger.LogError("Failed to create socket");
        return EXIT_FAILURE;
    }

    // Set listening socket options
    // Use default for now, so no setups are needed

    const int enabled = 1;
    const int setResult = ::setsockopt(
        listenerFd, 
        SOL_SOCKET, 
        SO_REUSEADDR, 
        &enabled, 
        sizeof(enabled));

    if (setResult == -1)
    {
        logger.LogError("Failed to set socket options");
        return EXIT_FAILURE;
    }

    logger.LogInfo("Setting socket options");

    // Bind socket to an address and port

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(SERVER_PORT);

    int bindResult = ::bind(
        listenerFd, 
        reinterpret_cast<sockaddr*>(&addr), 
        sizeof(addr));

    if (bindResult == -1)
    {
        logger.LogError("Failed to bind socket");
        return EXIT_FAILURE;
    }

    // Start listening on the socket

    int listenResult = ::listen(listenerFd, MAX_PENDING_CONNECTIONS);
    if (listenResult == -1)
    {
        logger.LogError("Failed to listen on socket");
        return EXIT_FAILURE;
    }

    logger.LogInfo(std::format(
        "Server is listening on localhost:{} (fd={})",
        SERVER_PORT,
        listenerFd));

    // Accept a client connection from the listening socket

    const int clientFd = ::accept(listenerFd, nullptr, nullptr);
    if (clientFd == -1)
    {
        logger.LogError("Failed to accept client connection");
        return EXIT_FAILURE;
    }

    logger.LogInfo(std::format("Client connected (fd={})", clientFd));

    // Read once from the connected client

    char buffer[BUFFER_SIZE];

    const ssize_t bytesRead = ::recv(clientFd, buffer, sizeof(buffer), 0);
    if (bytesRead == -1)
    {
        logger.LogError("Failed to read from client");
        return EXIT_FAILURE;
    }

    logger.LogInfo(std::format("Read {} bytes from client", bytesRead));

    // Send reply back to client

    std::string_view reply{"Hello, client!\r\n"};

    const ssize_t bytesSent = ::send(clientFd, reply.data(), reply.size(), 0);
    if (bytesSent == -1)
    {
        logger.LogError("Failed to send reply to client");
        return EXIT_FAILURE;
    }

    logger.LogInfo(std::format("Sent {} bytes to client", bytesSent));

    int closeResult = ::close(clientFd);
    if (closeResult == -1)
    {
        logger.LogError("Failed to close client socket");
        return EXIT_FAILURE;
    }

    logger.LogInfo("Server shutting down");

    return EXIT_SUCCESS;
}

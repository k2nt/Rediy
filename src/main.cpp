#include <format>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>

#include "logging/logging.h"

constexpr int MAX_PENDING_CONNECTIONS = 16;

int main()
{
    Logging::Logger logger{std::cout};

    // Create listening socket
    const int listener_fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listener_fd == -1)
    {
        logger.LogError("Failed to create socket");
        return EXIT_FAILURE;
    }

    // Set listening socket options
    // Use default for now

    // Bind socket to an address and port
    // Assume binding to localhost and port 5123 for now

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(5123);

    int bindResult = ::bind(
        listener_fd, 
        reinterpret_cast<sockaddr*>(&addr), 
        sizeof(addr));

    if (bindResult == -1)
    {
        logger.LogError("Failed to bind socket");
        return EXIT_FAILURE;
    }

    // Start listening on the socket

    int listenResult = ::listen(listener_fd, MAX_PENDING_CONNECTIONS);
    if (listenResult == -1)
    {
        logger.LogError("Failed to listen on socket");
        return EXIT_FAILURE;
    }

    logger.LogInfo(std::format("Server is listening on localhost:{}", 5123));

    const int client_fd = ::accept(listener_fd, nullptr, nullptr);
    if (client_fd == -1)
    {
        logger.LogError("Failed to accept client connection");
        return EXIT_FAILURE;
    }

    logger.LogInfo("Client connected");

    return EXIT_SUCCESS;
}

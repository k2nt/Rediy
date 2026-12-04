#include <cstdint>
#include <format>
#include <iostream>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include "net/net.h"
#include "logging/logging.h"

constexpr std::uint16_t BUFFER_SIZE = 1024;

int main()
{
    Logging::Logger logger{std::cout};

    // Create listening socket
    Net::UniqueFd listenSocket = Net::CreateTcpListenerSocket();
    logger.LogInfo("Created listening socket");

    // Set listening socket options
    // Use default for now, so no setups are needed
    Net::EnableAddressReuse(listenSocket);
    logger.LogInfo("Configured listening socket");

    // Bind socket to an address and port
    Net::BindAddressToSocket(
        listenSocket, 
        Net::Default::LOOPBACK_ADDRESS, 
        Net::Default::SERVER_PORT);

    // Start listening on the socket
    Net::ListenOnSocket(listenSocket, Net::Default::MAX_CONNECTIONS);

    logger.LogInfo(std::format(
        "Server is listening on {}:{} [fd={}]",
        Net::Default::LOOPBACK_ADDRESS,
        Net::Default::SERVER_PORT,
        listenSocket.Get()));

    // Accept a client connection from the listening socket
    Net::UniqueFd clientFd = Net::AcceptConnection(listenSocket);
    logger.LogInfo(std::format("Client connected [fd={}]", clientFd.Get()));

    // Read once from the connected client
    std::vector<char> clientData = Net::ReadFromSocket(clientFd, BUFFER_SIZE);
    logger.LogInfo(std::format("Read {} bytes from client", clientData.size()));

    // Send reply back to client
    constexpr std::string_view response = "Hello, client!\r\n";
    const std::size_t bytesSent = Net::ReplyClient(clientFd, response);
    logger.LogInfo(std::format("Sent {} bytes to client", bytesSent));

    // Close client and listening sockets
    Net::CloseSocket(clientFd);
    Net::CloseSocket(listenSocket);
    logger.LogInfo("Server shutting down");

    return EXIT_SUCCESS;
}

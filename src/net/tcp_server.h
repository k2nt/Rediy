#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "tcp_server_config.h"
#include "net/fd/unique_fd.h"
#include "logging/logging.h"

namespace Net
{

/**
 * A blocking IPv4 TCP server that accepts and handles one client at a time.
 *
 * The logger must remain valid for the lifetime of the server. The server owns
 * its listening socket and releases it during destruction.
 */
class TcpServer
{
public:
    /**
     * Constructs a server and creates its listening socket.
     *
     * Address reuse is configured immediately; binding and listening are
     * deferred until Run().
     *
     * @param logger Logger used for server and client events.
     * @param config Server configuration.
     * @throws std::system_error If the socket cannot be created or configured.
     */
    explicit TcpServer(Logging::Logger& logger, TcpServerConfig config = {});
    ~TcpServer() = default;

    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;
    TcpServer(TcpServer&&) = delete;
    TcpServer& operator=(TcpServer&&) = delete;

    /**
     * Starts the server and continuously accepts clients.
     *
     * This method blocks and handles one client at a time. Client-specific
     * system errors are logged before the server accepts the next connection.
     *
     * @throws std::invalid_argument If the server configuration is invalid.
     * @throws std::system_error If the listener cannot start or accept fails.
     */
    void Run();

private:
    [[nodiscard]] static Fd::UniqueFd createListenerSocket();
    void configureAddressReuse();
    void bindSocketToAddress();
    void listenOnSocket();
    Fd::UniqueFd acceptConnection();
    [[nodiscard]] std::vector<char> readFromSocket(const Fd::UniqueFd& clientSocket, std::size_t maxBytes);
    std::size_t replyClient(const Fd::UniqueFd& clientSocket, std::span<const char> reply);
    void handleClient(const Fd::UniqueFd& clientSocket);

private:
    Logging::Logger& m_logger;
    TcpServerConfig m_config;
    Fd::UniqueFd m_socket;
};

}

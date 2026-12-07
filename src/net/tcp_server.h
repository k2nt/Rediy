#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "tcp_server_config.h"
#include "net/fd/unique_fd.h"
#include "logging/logging.h"

namespace Net
{

class TcpServer
{
public:
    explicit TcpServer(Logging::Logger& logger, TcpServerConfig config = {});
    ~TcpServer() = default;

    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;
    TcpServer(TcpServer&&) = delete;
    TcpServer& operator=(TcpServer&&) = delete;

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

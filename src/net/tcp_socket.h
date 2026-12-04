#pragma once

#include <vector>
#include <span>
#include <string>
#include <cstdint>

#include "default/default.h"
#include "fd/unique_fd.h"

namespace Net
{

/**
 * Creates an IPv4 TCP socket without binding it or starting to listen.
 *
 * @return An owning descriptor for the new socket.
 * @throws std::system_error If socket creation fails.
 */
[[nodiscard]] Fd::UniqueFd CreateTcpListenerSocket();

/**
 * Enables SO_REUSEADDR before binding. This can allow a server to restart
 * while old connections remain in TIME_WAIT, but does not guarantee that
 * an address already in use can be bound again.
 *
 * @param socket The socket to configure. The caller retains ownership.
 * @throws std::system_error If setting the option fails.
 */
void EnableAddressReuse(Fd::UniqueFd& socket);

/**
 * Binds an IPv4 socket to a local address and port without starting to listen.
 *
 * @param socket The socket to bind. The caller retains ownership.
 * @param address A numeric IPv4 address. Defaults to 127.0.0.1 (loopback).
 * @param port The local port in host byte order. Defaults to 5123.
 * @throws std::invalid_argument If the IPv4 parser rejects the address.
 * @throws std::system_error If IPv4 conversion is unsupported or binding fails.
 */
void BindAddressToSocket(
    Fd::UniqueFd& socket, 
    const std::string& address = Net::Default::LOOPBACK_ADDRESS, 
    const std::uint16_t port = Net::Default::SERVER_PORT);

/**
 * Starts listening for incoming connections on a bound socket.
 *
 * @param socket The socket to listen on. The caller retains ownership.
 * @param backlog Requested queue length for connections waiting to be accepted.
 *                Defaults to the platform's SOMAXCONN value.
 * @throws std::system_error If the listen operation fails.
 */
void ListenOnSocket(
    Fd::UniqueFd& socket,
    const int backlog = Net::Default::MAX_CONNECTIONS);

/**
 * Accepts an incoming connection on a listening socket. 
 * Creates a client socket for the accepted connection.
 * This operation blocks until a connection is available.
 *
 * @param socket The listening socket. The caller retains ownership.
 * @return An owning descriptor for the new connection.
 * @throws std::system_error If the accept operation fails.
 */
[[nodiscard]] Fd::UniqueFd AcceptConnection(Fd::UniqueFd& socket);

/**
 * Reads up to maxBytes from a connected TCP socket.
 *
 * @param socket The socket to read from. The caller retains ownership.
 * @param maxBytes The maximum number of bytes to read.
 * @return A vector containing the bytes read.
 * @throws std::system_error If the read operation fails.
 */
[[nodiscard]] std::vector<char> ReadFromSocket(Fd::UniqueFd& socket, std::size_t maxBytes);

/**
 * Sends a reply to a connected TCP client.
 *
 * @param socket The socket to send the reply to. The caller retains ownership.
 * @param reply The data to send.
 * @return The number of bytes sent.
 * @throws std::system_error If the send operation fails.
 */
std::size_t ReplyClient(Fd::UniqueFd& socket, std::span<const char> reply);

/**
 * Closes a TCP socket.
 *
 * @param socket The socket to close. The caller retains ownership.
 * @throws std::system_error If the close operation fails.
 */
void CloseSocket(Fd::UniqueFd& socket);

}

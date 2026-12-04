#pragma once

#include <string>
#include <cstdint>

#include "default.h"
#include "unique_fd.h"

namespace Net
{

/**
 * Creates an IPv4 TCP socket without binding it or starting to listen.
 *
 * @return An owning descriptor for the new socket.
 * @throws std::system_error If socket creation fails.
 */
UniqueFd CreateTcpListenerSocket();

/**
 * Enables SO_REUSEADDR before binding. This can allow a server to restart
 * while old connections remain in TIME_WAIT, but does not guarantee that
 * an address already in use can be bound again.
 *
 * @param socket The socket to configure. The caller retains ownership.
 * @throws std::system_error If setting the option fails.
 */
void EnableAddressReuse(UniqueFd& socket);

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
    UniqueFd& socket, 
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
    UniqueFd& socket,
    const int backlog = Net::Default::MAX_CONNECTIONS);
}
 
#include <csignal>
#include <cstdlib>
#include <exception>
#include <iostream>

#include "net/net.h"
#include "logging/logging.h"

int main()
{
    // Ignore SIGPIPE signals to prevent the program from terminating when writing to a closed socket
    // Without this, writing to a closed client socket would generate a SIGPIPE signal and terminate the program
    std::signal(SIGPIPE, SIG_IGN);

    Logging::Logger logger{std::cout};

    try
    {
        Net::TcpServerConfig config{};
        Net::TcpServer server{logger, config};
        server.Run();
    }
    catch (const std::exception& ex)
    {
        logger.LogError(ex.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

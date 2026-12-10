#include <csignal>
#include <cstdlib>
#include <exception>
#include <iostream>

#include "config/rediy_config.h"
#include "logging/logging.h"
#include "net/net.h"

int main()
{
    // Ignore SIGPIPE signals to prevent the program from terminating when writing to a closed socket
    // Without this, writing to a closed client socket would generate a SIGPIPE signal and terminate the program
    std::signal(SIGPIPE, SIG_IGN);

    Config::RediyConfig config{};

    try
    {
        config.Validate();
    }
    catch (const std::exception& ex)
    {
        std::cerr << "Invalid config: " << ex.what() << '\n';
        return EXIT_FAILURE;
    }

    Logging::Logger logger{std::cout, config.Log};

    try
    {
        Net::TcpServer server{logger, config.Server};
        server.Run();
    }
    catch (const std::exception& ex)
    {
        logger.LogError(ex.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

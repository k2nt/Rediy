#include <cstdlib>
#include <exception>
#include <iostream>

#include "net/net.h"
#include "logging/logging.h"

int main()
{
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

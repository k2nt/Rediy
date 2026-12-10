cmake_minimum_required(VERSION 3.25)

project(Rediy VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(Rediy_core STATIC
    src/logging/log_config.cpp
    src/logging/logger.cpp
    src/resp/encoder.cpp
    src/resp/resp_config.cpp
)

target_include_directories(Rediy_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_compile_options(Rediy_core PRIVATE
    -Wall -Wextra -Wpedantic -Wconversion -Wshadow
)

add_library(Rediy_net STATIC
    src/config/rediy_config.cpp
    src/net/unique_fd.cpp
    src/net/tcp_server_config.cpp
    src/net/tcp_server.cpp
)

target_link_libraries(Rediy_net PUBLIC
    Rediy_core
)

target_compile_options(Rediy_net PRIVATE
    -Wall -Wextra -Wpedantic -Wconversion -Wshadow
)

add_executable(Rediy
    src/main.cpp
)

set_target_properties(Rediy PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

target_link_libraries(Rediy PRIVATE
    Rediy_net
)

target_compile_options(Rediy PRIVATE
    -Wall -Wextra -Wpedantic -Wconversion -Wshadow
)

include(CTest)

if(BUILD_TESTING)
    include(FetchContent)

    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
        GIT_SHALLOW TRUE
    )

    FetchContent_MakeAvailable(googletest)

    add_executable(Rediy_tests
        tests/smoke_test.cpp
        tests/logging_test.cpp
        tests/rediy_config_test.cpp
        tests/resp_encoder_test.cpp
        tests/unique_fd_test.cpp
        tests/tcp_server_test.cpp
    )

    set_target_properties(Rediy_tests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )

    target_link_libraries(Rediy_tests PRIVATE
        Rediy_net
        GTest::gtest_main
    )

    target_compile_options(Rediy_tests PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )

    include(GoogleTest)
    gtest_discover_tests(Rediy_tests)
endif()

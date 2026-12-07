cmake_minimum_required(VERSION 3.16)
project(ChronoVault LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

# Core OOP classes (Explorer, Mission, ChronoVault) shared by the server and the tests.
add_library(chronovault_core STATIC src/ChronoVault.cpp)
target_include_directories(chronovault_core PUBLIC include third_party)

# The web server executable.
add_executable(ChronoVault src/main.cpp)
target_link_libraries(ChronoVault PRIVATE chronovault_core Threads::Threads)
if(WIN32)
    target_link_libraries(ChronoVault PRIVATE ws2_32)
endif()

# Unit tests (run with: ctest --test-dir build --output-on-failure).
enable_testing()
add_executable(ChronoVaultTests tests/test_chronovault.cpp)
target_link_libraries(ChronoVaultTests PRIVATE chronovault_core)
add_test(NAME ChronoVaultTests COMMAND ChronoVaultTests WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

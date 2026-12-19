cmake_minimum_required(VERSION 3.20)
project(Roulette LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_library(roulette_shared STATIC
        Models/bet.cpp
        Models/clientinfo.cpp
        Models/color.cpp
        Models/messenger.cpp
        Models/outcome.cpp
        Models/wheel.cpp
        Utility/constants.cpp
        Utility/utility.cpp
)
target_link_libraries(roulette_shared PUBLIC Threads::Threads)

add_executable(Server Server/server.cpp Server/serverutility.cpp)
target_link_libraries(Server PRIVATE roulette_shared)

add_executable(Client Client/client.cpp Client/clientutility.cpp)
target_link_libraries(Client PRIVATE roulette_shared)

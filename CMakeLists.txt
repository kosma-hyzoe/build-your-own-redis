cmake_minimum_required(VERSION 3.13)

# Let IDE CMake profiles find the vcpkg installation created by setup-helper.sh.
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(_vcpkg_root "$ENV{VCPKG_ROOT}")
    if(NOT _vcpkg_root)
        set(_vcpkg_root "$ENV{HOME}/.local/vcpkg")
    endif()
    if(EXISTS "${_vcpkg_root}/scripts/buildsystems/vcpkg.cmake")
        set(CMAKE_TOOLCHAIN_FILE
                "${_vcpkg_root}/scripts/buildsystems/vcpkg.cmake"
                CACHE FILEPATH "vcpkg toolchain file")
    endif()
endif()

project(redis-starter-cpp)

set(CMAKE_CXX_STANDARD 23) # Enable the C++23 standard
set(THREADS_PREFER_PTHREAD_FLAG ON)

find_package(Threads REQUIRED)
find_package(asio CONFIG REQUIRED)

add_executable(redis
        src/main.cpp
        src/server.cpp
        src/server.hpp
        src/common.hpp
        src/protocol.cpp
        src/protocol.hpp
        src/Dict.cpp
        src/Dict.hpp)

target_link_libraries(redis PRIVATE asio asio::asio)
target_link_libraries(redis PRIVATE Threads::Threads)

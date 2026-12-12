cmake_minimum_required(VERSION 3.20)
project(threadpool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(threadpool main.cpp)
target_compile_options(threadpool PRIVATE -Wall -Wextra -Wpedantic -Werror)

find_package(Threads REQUIRED)
target_link_libraries(threadpool PRIVATE Threads::Threads)

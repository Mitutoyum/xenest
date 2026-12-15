cmake_minimum_required(VERSION 3.20)

project(Executor LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(shared)
add_subdirectory(backend)
add_subdirectory(frontend)
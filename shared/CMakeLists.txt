cmake_minimum_required(VERSION 3.20)

project(Shared LANGUAGES CXX)

add_library(Shared STATIC
    src/process.cpp
)

target_compile_features(Shared PUBLIC cxx_std_23)

set_target_properties(Shared PROPERTIES
    CXX_EXTENSIONS OFF
    OUTPUT_NAME "Executor.Shared"
)

target_include_directories(Shared PUBLIC
    include/
)
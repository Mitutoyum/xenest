include(FetchContent)

FetchContent_Declare(
    cpp_linenoise
    GIT_REPOSITORY https://github.com/yhirose/cpp-linenoise.git
    GIT_TAG master
)

FetchContent_MakeAvailable(cpp_linenoise)

add_executable(REPL
    src/main.cpp

    src/repl/repl.cpp

    src/repl/commands/command.cpp
    src/repl/commands/execute.cpp
    src/repl/commands/exit.cpp
    src/repl/commands/attach.cpp
    src/repl/commands/select.cpp
    src/repl/commands/set-autoinject.cpp
    src/repl/commands/set-autoexecute.cpp
)

target_compile_features(REPL PRIVATE
    cxx_std_23
)

set_target_properties(REPL PROPERTIES
    CXX_EXTENSIONS OFF
    OUTPUT_NAME "Executor.REPL"    
)

target_include_directories(REPL PRIVATE
    src/
)

target_link_libraries(REPL PRIVATE
    Backend
    Shared
    linenoise
)

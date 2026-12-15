set(LUAU_DIRECTORY
    "${CMAKE_CURRENT_SOURCE_DIR}/luau"
)

set(OUTPUT_DIRECTORY
    "${CMAKE_CURRENT_SOURCE_DIR}/generated"
)

set(INITSCRIPT_HEADER
    "${OUTPUT_DIRECTORY}/initscript.hpp"
)

set(INITSCRIPT_SOURCE
    "${OUTPUT_DIRECTORY}/initscript.lua"
)

set(INITSCRIPT_BYTECODE
    "${OUTPUT_DIRECTORY}/initscript.luac"
)

file(GLOB_RECURSE INITSCRIPT_SOURCES
    CONFIGURE_DEPENDS
    ${LUAU_DIRECTORY}/*
)

add_custom_command(
    OUTPUT
        "${INITSCRIPT_HEADER}"
        "${INITSCRIPT_SOURCE}"
        "${INITSCRIPT_BYTECODE}"

    COMMAND
        $<TARGET_FILE:build_initscript>
        "${LUAU_DIRECTORY}"
        "${OUTPUT_DIRECTORY}"

    DEPENDS
        build_initscript
        ${INITSCRIPT_SOURCES}

    COMMENT
        "Building initscript"

    VERBATIM
)

add_custom_target(BuildInitscript
    DEPENDS
        "${INITSCRIPT_HEADER}"
        "${INITSCRIPT_SOURCE}"
        "${INITSCRIPT_BYTECODE}"
)
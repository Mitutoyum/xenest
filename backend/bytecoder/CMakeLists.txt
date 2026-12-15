find_package(zstd REQUIRED)
find_package(xxHash REQUIRED)
find_package(blake3 CONFIG REQUIRED)
find_package(unofficial-luau CONFIG REQUIRED)

add_library(Bytecoder STATIC
    src/bytecoder/bytecoder.cpp
    src/bytecoder/signer/signer.cpp
    src/bytecoder/signer/bits.cpp
    src/bytecoder/signer/basis.cpp
)

target_compile_features(Bytecoder PUBLIC cxx_std_23)

set_target_properties(Bytecoder PROPERTIES
    CXX_EXTENSIONS OFF
)

target_include_directories(Bytecoder
    PUBLIC include/
    PRIVATE src/
)

target_link_libraries(Bytecoder
    PRIVATE
        zstd::libzstd
        BLAKE3::blake3
        xxHash::xxhash
    PUBLIC
        unofficial::luau::Luau.Compiler
        unofficial::luau::Luau.VM
)
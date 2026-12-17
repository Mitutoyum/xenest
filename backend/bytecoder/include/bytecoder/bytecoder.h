#pragma once

#include <string>
#include <expected>
#include <Luau/BytecodeBuilder.h>

#include "signer/signer.h"

namespace Executor {
    class Bytecoder {
    private:
        static constexpr uint8_t BYTECODE_SIGNATURE[4] = { 'R', 'S', 'B', '1' };
        static constexpr uint8_t BYTECODE_HASH_MULTIPLIER = 41;
        static constexpr uint32_t BYTECODE_HASH_SEED = 42u;

        Signer signer;
    public:
        std::string Compress(const std::string& bytecode) const;
        std::string Decompress(const std::string& compressed) const;
        std::expected<std::string, std::string> Compile(const std::string& source);
    };
}
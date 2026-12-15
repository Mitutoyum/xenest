#include "bytecoder/bytecoder.h"

#define XXH_INLINE_ALL

#include <vector>
#include <string>
#include <expected>

#include <zstd.h>
#include <xxhash.h>
#include <Luau/Compiler.h>
#include <Luau/BytecodeUtils.h>

namespace Executor {
    void BytecodeEncoder::encode(uint32_t* data, size_t count) {
        for (auto i = 0u; i < count;) {
            auto& opcode = *reinterpret_cast<uint8_t*>(data + i);
            i += Luau::getOpLength(LuauOpcode(opcode));
            opcode *= 227;
        }
    }

    std::expected<std::string, std::string> Bytecoder::Compile(const std::string& source) {
        const std::string bytecode = Luau::compile(source, {}, {}, &encoder);

        if (bytecode[0] == '\0') {
            std::string error_message = bytecode;
            error_message.erase(std::remove(error_message.begin(), error_message.end(), '\0'), error_message.end());
 
            return std::unexpected(error_message);
        }

        std::vector<uint8_t> signed_bytecode = signer.Sign(std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(bytecode.data()), bytecode.size()));

        return Compress(std::string(reinterpret_cast<const char*>(signed_bytecode.data()), signed_bytecode.size()));

        // return Compress(bytecode);
    }

    std::string Bytecoder::Compress(const std::string& bytecode) const {
        const auto MaxSize = ZSTD_compressBound(bytecode.size());
        auto Buffer = std::vector<char>(MaxSize + 8);

        memcpy(&Buffer[0], BYTECODE_SIGNATURE, 4);

        const auto Size = static_cast<uint32_t>(bytecode.size());
        memcpy(&Buffer[4], &Size, sizeof(Size));

        const auto compressed_size = ZSTD_compress(&Buffer[8], MaxSize, bytecode.data(), bytecode.size(), ZSTD_maxCLevel());
        if (ZSTD_isError(compressed_size))
            return "";

        const auto FinalSize = compressed_size + 8;
        Buffer.resize(FinalSize);

        const auto HashKey = XXH32(Buffer.data(), FinalSize, BYTECODE_HASH_SEED);
        const auto Bytes = reinterpret_cast<const uint8_t*>(&HashKey);

        for (auto i = 0u; i < FinalSize; ++i)
            Buffer[i] ^= (Bytes[i % 4] + i * BYTECODE_HASH_MULTIPLIER) & 0xFF;

        return std::string(Buffer.data(), FinalSize);
    }

    std::string Bytecoder::Decompress(const std::string& compressed) const {
        if (compressed.size() < 8)
            return "";

        auto CompressedData = std::vector<char>(compressed.begin(), compressed.end());
        auto HeaderBuffer = std::vector<uint8_t>(4);

        for (auto i = 0u; i < 4; ++i) {
            HeaderBuffer[i] = CompressedData[i] ^ BYTECODE_SIGNATURE[i];
            HeaderBuffer[i] = (HeaderBuffer[i] - i * BYTECODE_HASH_MULTIPLIER);
        }

        for (auto i = 0u; i < CompressedData.size(); ++i) {
            const auto XorValue = (HeaderBuffer[i % 4] + i * BYTECODE_HASH_MULTIPLIER);
            CompressedData[i] ^= XorValue;
        }

        const auto HashValue = *reinterpret_cast<const uint32_t*>(HeaderBuffer.data());
        const auto Rehash = XXH32(CompressedData.data(), CompressedData.size(), BYTECODE_HASH_SEED);
        if (Rehash != HashValue)
            return "";

        const auto DecompressedSize = *reinterpret_cast<const uint32_t*>(&CompressedData[4]);

        auto Decompressed = std::string(DecompressedSize, '\0');
        const auto ActualSize = ZSTD_decompress(&Decompressed[0], DecompressedSize, &CompressedData[8], CompressedData.size() - 8);

        if (ZSTD_isError(ActualSize) || ActualSize != DecompressedSize)
            return "";

        return Decompressed;
    }
}
#include "file.h"

namespace Executor::File {
    std::expected<std::filesystem::path, std::string> ResolvePath(const std::filesystem::path& base, const std::filesystem::path& input) {
        if (input.is_absolute() || input.has_root_name())
            return std::unexpected("absolute paths are not allowed");

        std::error_code ec;
        std::filesystem::path canonical_workspace = std::filesystem::weakly_canonical(base, ec);

        if (ec)
            return std::unexpected(ec.message());

        auto output = std::filesystem::weakly_canonical(canonical_workspace / input, ec);

        if (ec)
            return std::unexpected(ec.message());

        const auto relative =
            output.lexically_relative(canonical_workspace);

        if (relative.empty() || relative.is_absolute() || *relative.begin() == "..") {
            return std::unexpected("path is outside workspace");
        }

        return output;
    }
}
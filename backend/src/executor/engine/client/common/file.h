#pragma once

#include <expected>
#include <filesystem>

namespace Executor::File {
    std::expected<std::filesystem::path, std::string> ResolvePath(const std::filesystem::path& base, const std::filesystem::path& input);
}
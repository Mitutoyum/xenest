#pragma once

#include <filesystem>

namespace Executor {
    struct Paths {
        std::filesystem::path root;
        std::filesystem::path workspace;
        std::filesystem::path autoexec;

        Paths();
    };
}
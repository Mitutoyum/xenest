#pragma once

#include <filesystem>
#include <functional>
#include <string>

namespace Executor {
    struct Context {
        bool running;
        std::filesystem::path script_path;
        std::function<void(const std::string&)> print;
    };
}
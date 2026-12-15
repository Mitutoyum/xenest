#pragma once

#include <string>
#include <string_view>

namespace Executor::Identity {
    std::string GenerateGUID();
    std::string GetHardwareID();
}
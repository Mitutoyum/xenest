#pragma once

#include <string>
#include <cstdint>
#include <optional>
#include <string_view>

namespace Executor::String {
    uintptr_t StringToAddress(const std::string& string);
    std::string AddressToString(uintptr_t address);
}
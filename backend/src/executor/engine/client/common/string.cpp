#include "string.h"

#include <string>
#include <string_view>
#include <sstream>
#include <vector>
#include <optional>
#include <cstdint>

namespace Executor::String {
    uintptr_t StringToAddress(const std::string& string) {
        uintptr_t address = static_cast<uintptr_t>(std::stoull(string, nullptr, 16));

        return address;
    }

    std::string AddressToString(uintptr_t address) {
        std::ostringstream oss;
        oss << std::hex << address;
        std::string string = oss.str();
        return string;
    }
}
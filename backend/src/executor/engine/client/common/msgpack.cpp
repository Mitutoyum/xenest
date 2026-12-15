#include "msgpack.h"
#include "string.h"

#include <string>
#include <vector>
#include <map>

namespace Executor::MsgPack {
    bool IsMissingKeys(const MsgPackMap& data, const std::vector<std::string>& keys) {
        for (const auto& key : keys) {
            if (!data.contains(key)) {
                return true;
            }
        }

        return false;
    }

    uintptr_t GetAddress(const MsgPackMap& data, const std::string& key) {
        return String::StringToAddress(
            data.at(key).as<std::string>()
        );
    }
}
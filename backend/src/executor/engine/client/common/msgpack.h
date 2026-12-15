#pragma once

#include <map>
#include <string>
#include <vector>

#include <msgpack.hpp>

namespace Executor::MsgPack {
    using MsgPackMap = std::map<std::string, msgpack::object>;

    bool IsMissingKeys(const MsgPackMap& data, const std::vector<std::string>& keys);
    uintptr_t GetAddress(const MsgPackMap& data, const std::string& key);

    template <typename T>
    std::string Serialize(const T& data) {
        msgpack::sbuffer buffer;
        msgpack::pack(buffer, data);

        return std::string(buffer.data(), buffer.size());
    }
}
#include "message.h"

namespace Executor {
    Message::Message(msgpack::object_handle handle) : handle(std::move(handle)), data(handle.get().as<std::map<std::string, msgpack::object>>()) {}

    bool Message::Has(const std::string& key) const {
        return data.contains(key);
    }

    void Message::Clear() {
        data.clear();
    }

    std::string Message::Serialize() const {
        msgpack::sbuffer buffer;
        msgpack::pack(buffer, data);

        return std::string(buffer.data(), buffer.size());
    }

    Message Message::Deserialize(const std::string& data) {
        auto oh = msgpack::unpack(data.data(), data.size());
        return Message(std::move(oh));
    }
}
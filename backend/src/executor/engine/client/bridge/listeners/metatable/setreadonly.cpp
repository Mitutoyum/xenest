#include "setreadonly.h"

#include "services/logger.h"

#include "client/bridge/bridge.h"
#include "client/common/string.h"

#include "client/memory/offsets.h"
#include "client/memory/luau/luatable.h"

namespace Executor::Listeners {
    SetReadOnly::SetReadOnly(Bridge& bridge, const Process& process, const Logger& logger) : bridge(bridge), process(process), logger(logger) {}

    std::string SetReadOnly::GetAction() const {
        return "setreadonly";
    }

    void SetReadOnly::Callback(const Message& data) {
        Message response;
        response.Set("type", "response");

        if (data.Has("id"))
            response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("table") || !data.Has("state")) {
            if (data.Has("id")) {
                response.Set("message", "missing required fields");
                response.Set("success", false);
                bridge.Send(response);
            }

            return;
        }

        Luau::LuaTable table(String::StringToAddress(data.Get<std::string>("table")), &process);

        table.SetReadOnly(data.Get<bool>("state"));

        // if (data.Get<bool>("state")) {

        //     uint8_t r = table.ReadFrom<uint8_t>(Offsets::LuaTable::ReadOnly);

        //     r |= 2;

        //     table.WriteTo<uint8_t>(Offsets::LuaTable::ReadOnly, r);

        //     logger.Info("Has Metacache: " + std::to_string((r & 2) != 0) + "\n");

        // }

        if (!data.Has("id"))
            return;

        response.Set("success", true);
        bridge.Send(response);
    }
}
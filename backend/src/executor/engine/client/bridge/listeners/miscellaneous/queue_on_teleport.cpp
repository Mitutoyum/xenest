#include "queue_on_teleport.h"

#include "client/bridge/bridge.h"
#include "client/process.h"
#include "client/teleport_queue.h"

#include "client/common/msgpack.h"
#include "client/common/string.h"

#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/tstring.h"

namespace Executor::Listeners {
    QueueOnTeleport::QueueOnTeleport(Bridge& bridge, const Process& process, TeleportQueue& teleport_queue) : bridge(bridge), process(process), teleport_queue(teleport_queue) {}

    std::string QueueOnTeleport::GetAction() const {
        return "queue_on_teleport";
    }

    void QueueOnTeleport::Callback(const Message& data) {
        Message response;
        response.Set("type", "response");

        if (data.Has("id"))
            response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("placeholder")) {
            if (data.Has("id")) {
                response.Set("message", "missing required fields");
                response.Set("success", false);
                bridge.Send(response);
            }

            return;
        }

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TString tstring(placeholder.Array().GetValue<uintptr_t>(), &process);
        std::string source = tstring.Data();

        teleport_queue.Push(source);

        if (!data.Has("id"))
            return;

        response.Set("success", true);
        bridge.Send(response);
    }
}
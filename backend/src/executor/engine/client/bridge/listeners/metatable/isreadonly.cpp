#include "isreadonly.h"

#include "client/bridge/bridge.h"
#include "client/common/string.h"

#include "client/memory/luau/luatable.h"

namespace Executor::Listeners {
    IsReadOnly::IsReadOnly(Bridge& bridge, const Process& process)
        : bridge(bridge), process(process) {}

    std::string IsReadOnly::GetAction() const {
        return "isreadonly";
    }

    void IsReadOnly::Callback(const Message& data) {
        if (!data.Has("id"))
            return;

        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("table")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::LuaTable table(String::StringToAddress(data.Get<std::string>("table")), &process);

        response.Set("isreadonly", table.GetReadOnly());
        response.Set("success", true);
        bridge.Send(response);
    }
}

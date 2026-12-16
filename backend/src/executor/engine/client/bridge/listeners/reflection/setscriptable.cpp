#include "setscriptable.h"

#include "services/logger.h"

#include "client/bridge/bridge.h"
#include "client/common/string.h"

#include "client/memory/roblox/instance.h"
#include "client/memory/roblox/propertydescriptor.h"

#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/udata.h"

namespace Executor::Listeners {
    SetScriptable::SetScriptable(Bridge& bridge, const Process& process, const Logger& logger) : bridge(bridge), process(process), logger(logger) {}

    std::string SetScriptable::GetAction() const {
        return "setscriptable";
    }

    void SetScriptable::Callback(const Message& data) {
        if (!data.Has("id")) return;

        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("placeholder") || !data.Has("property") || !data.Has("state")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::Udata userdata(placeholder.Array().GetValue<uintptr_t>(), &process);
        Roblox::Instance instance(userdata.ReadData<uintptr_t>(0x0), &process);

        std::string property_name = data.Get<std::string>("property");
        Roblox::PropertyDescriptor property = instance.GetProperty(property_name);

        bool state = data.Get<bool>("state");

        if (property.IsValid()) {
            response.Set("was_scriptable", property.IsScriptable());
            property.SetScriptable(state);
        }

        response.Set("success", true);
        bridge.Send(response);
    }
}

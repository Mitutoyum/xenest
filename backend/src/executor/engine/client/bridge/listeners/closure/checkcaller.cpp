#include "checkcaller.h"

#include "client/bridge/bridge.h"
#include "client/common/string.h"
#include "client/container.h"

#include "client/memory/luau/luastate.h"
#include "client/memory/luau/extraspace.h"
#include "client/memory/roblox/luasourcecontainer.h"

namespace Executor::Listeners {
    CheckCaller::CheckCaller(Bridge& bridge, const Process& process, const Container& container) : bridge(bridge), process(process), container(container) {}

    std::string CheckCaller::GetAction() const {
        return "checkcaller";
    }

    void CheckCaller::Callback(const Message& data) {
        if (!data.Has("id")) return;

        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("thread")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::LuaState thread(String::StringToAddress(data.Get<std::string>("thread")), &process);
        Luau::ExtraSpace userdata = thread.UserData();
        Roblox::LuaSourceContainer source = userdata.Source();

        bool is_caller = (!source.IsValid() || source.Self() == container.main_module.Self());

        response.Set("is_caller", is_caller);
        response.Set("success", true);
        bridge.Send(response);
    }
}

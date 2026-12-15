#include "setthreadidentity.h"
#include "client/common/string.h"

#include "client/bridge/bridge.h"
#include "client/common/msgpack.h"

#include "client/memory/luau/luastate.h"
#include "client/memory/luau/extraspace.h"

namespace Executor::Listeners {
    SetThreadIdentity::SetThreadIdentity(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string SetThreadIdentity::GetAction() const {
        return "setthreadidentity";
    }

    void SetThreadIdentity::Callback(const Message& data) {
        Message response;
        response.Set("type", "response");

        if (data.Has("id"))
            response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("thread") || !data.Has("identity")) {
            if (!data.Has("id")) {
                response.Set("message", "missing required fields");
                response.Set("success", false);
                bridge.Send(response);
            }

            return;
        }

        Luau::LuaState thread(String::StringToAddress(data.Get<std::string>("thread")), &process);
        Luau::ExtraSpace userdata = thread.UserData();

        int identity = data.Get<int>("identity");
        uintptr_t capabilities = Luau::ExtraSpace::IdentityToCapabilities(identity);

        userdata.SetIdentity(identity);
        userdata.SetCapabilities(capabilities);

        if (!data.Has("id"))
            return;

        response.Set("success", true);
        bridge.Send(response);
    }
}

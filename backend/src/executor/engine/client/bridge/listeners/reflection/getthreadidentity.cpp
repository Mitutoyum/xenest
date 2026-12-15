#include "getthreadidentity.h"
#include "client/common/string.h"

#include "client/bridge/bridge.h"
#include "client/common/msgpack.h"

#include "client/memory/luau/luastate.h"
#include "client/memory/luau/extraspace.h"

namespace Executor::Listeners {
    GetThreadIdentity::GetThreadIdentity(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}
    
    std::string GetThreadIdentity::GetAction() const {
        return "getthreadidentity";
    }

    void GetThreadIdentity::Callback(const Message& data) {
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
        int identity = userdata.GetIdentity();

        response.Set("identity", identity);
        response.Set("success", true);
        bridge.Send(response);
    }
}

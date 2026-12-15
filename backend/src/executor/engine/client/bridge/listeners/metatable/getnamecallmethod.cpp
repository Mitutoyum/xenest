#include "getnamecallmethod.h"

#include "client/bridge/bridge.h"
#include "client/common/string.h"

#include "client/memory/luau/luastate.h"
#include "client/memory/luau/tstring.h"

namespace Executor::Listeners {
    GetNamecallMethod::GetNamecallMethod(Bridge& bridge, const Process& process)
        : bridge(bridge), process(process) {}

    std::string GetNamecallMethod::GetAction() const {
        return "getnamecallmethod";
    }

    void GetNamecallMethod::Callback(const Message& data) {
        if (!data.Has("id"))
            return;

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
        Luau::TString namecall = thread.Namecall();

        if (namecall.IsValid())
            response.Set("namecall", namecall.Data());

        response.Set("success", true);
        bridge.Send(response);
    }
}

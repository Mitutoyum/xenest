#include "getscriptfromthread.h"
#include "client/common/string.h"

#include "client/bridge/bridge.h"
#include "client/bridge/helpers/pushinstance.h"

#include "client/memory/luau/typetag.h"
#include "client/memory/luau/extraspace.h"
#include "client/memory/luau/luastate.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/udata.h"
#include "client/memory/luau/tvalue.h"

namespace Executor::Listeners {
    GetScriptFromThread::GetScriptFromThread(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}
    
    std::string GetScriptFromThread::GetAction() const {
        return "getscriptfromthread";
    }

    void GetScriptFromThread::Callback(const Message& data) {
        if (!data.Has("id")) return;

        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("current_thread") || !data.Has("target_thread") || !data.Has("placeholder")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::LuaState current_thread(String::StringToAddress(data.Get<std::string>("current_thread")), &process);
        Luau::LuaState target_thread(String::StringToAddress(data.Get<std::string>("target_thread")), &process);

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();

        Roblox::LuaSourceContainer target_source = target_thread.UserData().Source();

        auto udata = Luau::PushInstance<Roblox::LuaSourceContainer>(bridge, process, current_thread, { target_source });

        if (!udata) {
            response.Set("message", udata.error());
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        array.SetValue<uintptr_t>(udata.value()[0].Self());
        array.SetTypeTag(Luau::LUA_TUSERDATA);

        response.Set("success", true);
        bridge.Send(response);
    }
}

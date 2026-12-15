#include "getrenv.h"

#include "client/bridge/bridge.h"

#include "client/common/msgpack.h"
#include "client/common/string.h"

#include "client/memory/luau/typetag.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/luastate.h"
#include "client/memory/luau/globalstate.h"

namespace Executor::Listeners {
    GetRenv::GetRenv(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string GetRenv::GetAction() const {
        return "getrenv";
    }

    void GetRenv::Callback(const Message& data) {
        if (!data.Has("id")) return;

        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("thread") || !data.Has("placeholder")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::LuaState thread(String::StringToAddress(data.Get<std::string>("thread")), &process);
        Luau::GlobalState global = thread.Global();
        Luau::LuaState mainthread = global.MainThread();

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();

        array.SetValue<uintptr_t>(mainthread.GetGT().Self());
        array.SetTypeTag(Luau::LUA_TTABLE);

        response.Set("success", true);
        bridge.Send(response);
    }
}
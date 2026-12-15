#include "getrawmetatable.h"

#include "client/bridge/bridge.h"
#include "client/common/string.h"

#include "client/memory/luau/typetag.h"
#include "client/memory/luau/luastate.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/luauobject.h"
#include "client/memory/luau/luauclass.h"
#include "client/memory/luau/globalstate.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/udata.h"

namespace Executor::Listeners {
    GetRawMetatable::GetRawMetatable(Bridge& bridge, const Process& process)
        : bridge(bridge), process(process) {}

    std::string GetRawMetatable::GetAction() const {
        return "getrawmetatable";
    }

    void GetRawMetatable::Callback(const Message& data) {
        if (!data.Has("id"))
            return;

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

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();
        uintptr_t value = array.GetValue<uintptr_t>();
        int tt = array.GetTypeTag();

        Luau::LuaTable metatable;

        switch (tt) {
        case Luau::LUA_TTABLE: {
            Luau::LuaTable table(value, &process);
            metatable = table.GetMetatable();
            break;
        }
        case Luau::LUA_TUSERDATA: {
            Luau::Udata udata(value, &process);
            metatable = udata.GetMetatable();
            break;
        }
        case Luau::LUA_TOBJECT: {
            Luau::LuauObject object(value, &process);
            metatable = object.GetLClass().GetInstanceMetatable();
            break;
        }
        default: {
            metatable = Luau::LuaTable(global.ReadFrom<uintptr_t>(Offsets::GlobalState::MT + 8 * tt), &process);
            break;
        }
        }

        if (metatable.IsValid()) {
            array[1].SetValue(metatable.Self());
            array[1].SetTypeTag(Luau::LUA_TTABLE);
        }

        response.Set("success", true);
        bridge.Send(response);
    }
}

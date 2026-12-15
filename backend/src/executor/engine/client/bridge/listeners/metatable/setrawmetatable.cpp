#include "setrawmetatable.h"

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
    SetRawMetatable::SetRawMetatable(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string SetRawMetatable::GetAction() const {
        return "setrawmetatable";
    }

    void SetRawMetatable::Callback(const Message& data) {
        Message response;
        response.Set("type", "response");

        if (data.Has("id"))
            response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("thread") || !data.Has("placeholder")) {
            if (data.Has("id")) {
                response.Set("message", "missing required fields");
                response.Set("success", false);
                bridge.Send(response);
            }

            return;
        }

        Luau::LuaState thread(String::StringToAddress(data.Get<std::string>("thread")), &process);
        Luau::GlobalState global = thread.Global();

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();
        
        uintptr_t value = array.GetValue<uintptr_t>();
        int tt = array.GetTypeTag();

        Luau::LuaTable metatable(array[1].GetValue<uintptr_t>(), &process);

        switch (tt) {
        case Luau::LUA_TTABLE: {
            Luau::LuaTable table(value, &process);
            table.SetMetatable(metatable);
            break;
        }
        case Luau::LUA_TUSERDATA: {
            Luau::Udata udata(value, &process);
            udata.SetMetatable(metatable);
            break;
        }
        case Luau::LUA_TOBJECT: {
            Luau::LuauObject object(value, &process);
            object.GetLClass().SetInstanceMetatable(metatable);
            break;
        }
        default: {
            global.WriteTo<uintptr_t>(Offsets::GlobalState::MT + 0x8 * tt, metatable.Self());
            break;
        }
        }

        if (!data.Has("id"))
            return;

        response.Set("success", true);
        bridge.Send(response);
    }
}

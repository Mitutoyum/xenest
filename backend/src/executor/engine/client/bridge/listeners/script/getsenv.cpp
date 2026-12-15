#include "getsenv.h"
#include "client/common/string.h"

#include "client/bridge/bridge.h"
#include "client/common/msgpack.h"

#include "client/memory/roblox/instance.h"
#include "client/memory/roblox/localscript.h"
#include "client/memory/roblox/modulescript.h"

#include "client/memory/luau/typetag.h"
#include "client/memory/luau/luastate.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/udata.h"
#include "client/memory/luau/tvalue.h"

namespace Executor::Listeners {
    GetSenv::GetSenv(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string GetSenv::GetAction() const {
        return "getsenv";
    }

    void GetSenv::Callback(const Message& data) {
        if (!data.Has("id")) return;

        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("placeholder")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);

            bridge.Send(response);
            return;
        }

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();

        Luau::Udata userdata(array.GetValue<uintptr_t>(), &process);
        Roblox::Instance script(userdata.ReadData<uintptr_t>(0x0), &process);

        Luau::LuaState thread;

        if (script.ClassName() == "LocalScript") {
            thread = Roblox::LocalScript(script).Thread();
        }
        else if (script.ClassName() == "ModuleScript") {
            thread = Roblox::ModuleScript(script).Thread();
        }

        if (thread.IsValid()) {
            array[1].SetValue<uintptr_t>(thread.GetGT().Self());
            array[1].SetTypeTag(Luau::LUA_TTABLE);
        }

        response.Set("success", true);
        bridge.Send(response);
    }
}

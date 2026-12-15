#include "getscripthash.h"

#include "services/logger.h"

#include "client/bridge/bridge.h"

#include "client/common/string.h"
#include "client/common/cryptography.h"

#include "client/memory/roblox/modulescript.h"
#include "client/memory/roblox/localscript.h"

#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/udata.h"

namespace Executor::Listeners {
    GetScriptHash::GetScriptHash(Bridge& bridge, const Process& process, const Logger& logger) : bridge(bridge), process(process), logger(logger) {}

    std::string GetScriptHash::GetAction() const {
        return "getscripthash";
    }

    void GetScriptHash::Callback(const Message& data) {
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
        Luau::Udata userdata(placeholder.Array().GetValue<uintptr_t>(), &process);
        Roblox::Instance script(userdata.ReadData<uintptr_t>(0x0), &process);

        std::string bytecode;

        if (script.ClassName() == "LocalScript") {
            Roblox::LocalScript localscript(script);
            bytecode = localscript.GetBytecode();
        }
        else if (script.ClassName() == "ModuleScript") {
            Roblox::ModuleScript modulescript(script);
            bytecode = modulescript.GetBytecode();
        }
        else {
            bytecode = "";
        };

        if (!bytecode.empty())
            response.Set("hash", Cryptography::SHA384(bytecode));

        response.Set("success", true);
        bridge.Send(response);
    }
}

#include "getscriptclosure.h"

#include "client/bridge/bridge.h"
#include "client/common/string.h"

#include "client/memory/roblox/modulescript.h"
#include "client/memory/roblox/localscript.h"
#include "client/memory/roblox/fflagdatabank.h"
#include "client/memory/roblox/valuegetset.h"

#include "client/memory/luau/luatable.h"
#include "client/memory/luau/udata.h"
#include "client/memory/luau/tvalue.h"

namespace Executor::Listeners {
    GetScriptClosure::GetScriptClosure(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string GetScriptClosure::GetAction() const {
        return "getscriptclosure";
    }

    void GetScriptClosure::Callback(const Message& data) {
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

        Roblox::FFlagDataBank fflagdatabank = Roblox::FFlagDataBank::Get(process);

        if (!fflagdatabank.IsValid()) {
            response.Set("message", "invalid FFlagDataBank");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Roblox::ValueGetSet enableloadmodule = fflagdatabank.FindFFlag("EnableLoadModule");

        if (!enableloadmodule.IsValid()) {
            response.Set("message", "failed to find EnabeLoadModule FFlag");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        enableloadmodule.Set<int>(1);

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();

        Luau::Udata target_userdata(array.GetValue<uintptr_t>(), &process);
        Roblox::Instance target_script(target_userdata.ReadData<uintptr_t>(0x0), &process);

        Luau::Udata replacement_userdata(array[1].GetValue<uintptr_t>(), &process);
        Roblox::ModuleScript replacement_script(replacement_userdata.ReadData<uintptr_t>(0x0), &process);


        std::string bytecode;

        if (target_script.ClassName() == "LocalScript") {
            Roblox::LocalScript localscript(target_script);
            bytecode = localscript.GetBytecode();
        }
        else if (target_script.ClassName() == "ModuleScript") {
            Roblox::ModuleScript modulescript(target_script);
            bytecode = modulescript.GetBytecode();
        }
        else {
            bytecode = "";
        };

        if (bytecode.empty()) {
            response.Set("empty", true);
        } else {
            response.Set("empty", false);
        }

        if (!bytecode.empty()) {
            replacement_script.SetBytecode(bytecode);
        }

        response.Set("success", true);
        bridge.Send(response);
    }
}
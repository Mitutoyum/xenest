#include "getgenv.h"
#include "client/common/string.h"

#include "client/bridge/bridge.h"
#include "client/common/msgpack.h"

#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/luastate.h"
#include "client/memory/luau/closure.h"
#include "client/memory/luau/callinfo.h"
#include "client/memory/luau/globalstate.h"

namespace Executor::Listeners {
    GetGenv::GetGenv(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string GetGenv::GetAction() const {
        return "getgenv";
    }

    void GetGenv::Callback(const Message& data) {
        if (!data.Has("id")) return;

        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("thread") || !data.Has("placeholder") || !data.Has("closure")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::LuaState thread(String::StringToAddress(data.Get<std::string>("thread")), &process);
        Luau::CallInfo ci = thread.CI()[-2];

        if (!ci.IsValid()) {
            response.Set("message", "invalid call frame");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();

        // array.SetTypeTag(6);

        //if (ci.Self() == thread.BaseCI().Self()) {
        //    array.SetValue<uintptr_t>(0x0, thread.GetGT().Self());
        //}
        //else {
   
        //std::string closure_string = data.Get<std::string>("closure");
        //uintptr_t closure_address = Utils::StringToAddress(closure_string);
        Luau::Closure closure(String::StringToAddress(data.Get<std::string>("closure")), &process);

        //std::string placeholder_string = data.Get<std::string>("placeholder");
        //uintptr_t placeholder_address = Utils::StringToAddress(placeholder_string);
        //Luau::LuaTable placeholder(placeholder_address, process);
        //Luau::TValue array = placeholder.Array();

        //array.SetTypeTag(6);

        //if (current_callinfo.Self() == thread.BaseCI().Self()) {
        //    array.SetValue<uintptr_t>(0x0, thread.GetGT().Self());
        //}
        //else {
        //    array.SetValue<uintptr_t>(0x0, Luau::Closure(current_callinfo.Func().GetValue<uintptr_t>(0x0), process).GetEnv().Self());
        //}

        array.SetValue(closure.GetEnv().Self());
        array.SetTypeTag(6);

        response.Set("success", true);
        bridge.Send(response);
    }
}

#include "setstack.h"
#include "client/common/string.h"

#include "client/bridge/bridge.h"

#include "client/common/msgpack.h"
#include "client/common/math.h"

#include "client/memory/luau/typetag.h"
#include "client/memory/luau/luastate.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/closure.h"
#include "client/memory/luau/callinfo.h"

namespace Executor::Listeners {
    SetStack::SetStack(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string SetStack::GetAction() const {
        return "setstack";
    }

    void SetStack::Callback(const Message& data) {
        if (!data.Has("id")) return;

        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("thread") || !data.Has("closure") || !data.Has("level") || !data.Has("index") || !data.Has("placeholder")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::Closure closure(String::StringToAddress(data.Get<std::string>("closure")), &process);

        if (closure.IsC()) {
            response.Set("message", "stack level points to a C closure, Lua closure expected");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::LuaState thread(String::StringToAddress(data.Get<std::string>("thread")), &process);

        int level = data.Get<int>("level");
        Luau::CallInfo ci = thread.CI()[-level];

        if (!ci.IsValid()) {
            response.Set("message", "invalid call frame");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::Closure func(ci.Func().GetValue<uintptr_t>(), &process);

        if (func.Self() != closure.Self()) {
            response.Set("message", "invalid call frame");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::TValue base = ci.Base();
        Luau::TValue top = ci.Top();

        int index = data.Get<int>("index");
        int size = (top.Self() - base.Self()) / 16;

        if (index > size) {
            response.Set("message", "index out of range");
            bridge.Send(response);
            return;
        }

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();
        int tt = array.GetTypeTag();

        Luau::TValue value = base[index - 1];

        switch (tt) {
        case Luau::LUA_TNIL: {
            value.SetTypeTag(tt);
            break;
        }
        case Luau::LUA_TBOOLEAN: {
            value.SetTypeTag(tt);
            value.SetValue<int>(array.GetValue<int>());
            break;
        }
        case Luau::LUA_TNUMBER: {
            value.SetTypeTag(tt);
            value.SetValue<double>(array.GetValue<double>());
            break;
        }
        case Luau::LUA_TVECTOR: {
            value.SetTypeTag(tt);
            value.SetValue<Math::Vector3>(array.GetValue<Math::Vector3>());
            break;
        }

        case Luau::LUA_TLIGHTUSERDATA:
        case Luau::LUA_TSTRING:
        case Luau::LUA_TTABLE:
        case Luau::LUA_TFUNCTION:
        case Luau::LUA_TUSERDATA:
        case Luau::LUA_TTHREAD:
        case Luau::LUA_TBUFFER:
        case Luau::LUA_TCLASS:
        case Luau::LUA_TOBJECT: {
            value.SetTypeTag(tt);
            value.SetValue<uintptr_t>(array.GetValue<uintptr_t>());
            break;
        }
        default: {
            break;
        }
        }

        response.Set("success", true);
        bridge.Send(response);
    }
}

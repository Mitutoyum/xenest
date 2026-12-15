#include "getupvalue.h"
#include "client/common/string.h"

#include "client/bridge/bridge.h"
#include "client/common/msgpack.h"
#include "client/common/math.h"

#include "client/memory/luau/typetag.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/closure.h"
#include "client/memory/luau/upval.h"

namespace Executor::Listeners {
    GetUpvalue::GetUpvalue(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string GetUpvalue::GetAction() const {
        return "getupvalue";
    }

    void GetUpvalue::Callback(const Message& data) {
        if (!data.Has("id")) return;

        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("closure") || !data.Has("index") || !data.Has("placeholder")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::Closure closure(String::StringToAddress(data.Get<std::string>("closure")), &process);

        if (closure.IsC()) {
            response.Set("message", "lua function expected");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        int index = data.Get<int>("index");
        uint8_t nupvalues = closure.GetNUpvalues();

        if (index > static_cast<int>(nupvalues)) {
            response.Set("message", "index out of range");
            bridge.Send(response);
            return;
        }

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();

        Luau::TValue upvalues = closure.Uprefs();
        Luau::TValue upvalue = upvalues[index - 1];
        Luau::TValue value;

        if (upvalue.GetTypeTag() == Luau::LUA_TUPVAL) {
            value = Luau::UpVal(upvalue.GetValue<uintptr_t>(), &process).V();
        }
        else {
            value = upvalue;
        }

        int tt = value.GetTypeTag();

        switch (tt) {
        case Luau::LUA_TNIL: {
            array.SetTypeTag(tt);
            break;
        }
        case Luau::LUA_TBOOLEAN: {
            array.SetTypeTag(tt);
            array.SetValue<int>(value.GetValue<int>());
            break;
        }
        case Luau::LUA_TNUMBER: {
            array.SetTypeTag(tt);
            array.SetValue<double>(value.GetValue<double>());
            break;
        }
        case Luau::LUA_TVECTOR: {
            array.SetTypeTag(tt);
            array.SetValue<Math::Vector3>(value.GetValue<Math::Vector3>());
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
            array.SetTypeTag(tt);
            array.SetValue<uintptr_t>(value.GetValue<uintptr_t>());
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

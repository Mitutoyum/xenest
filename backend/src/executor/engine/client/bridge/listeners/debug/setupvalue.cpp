#include "setupvalue.h"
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
    SetUpvalue::SetUpvalue(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string SetUpvalue::GetAction() const {
        return "setupvalue";
    }

    void SetUpvalue::Callback(const Message& data) {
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
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        int index = data.Get<int>("index");
        uint8_t nupvalues = closure.GetNUpvalues();

        if (index > static_cast<int>(nupvalues)) {
            response.Set("message", "index out of range");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();
        int tt = array.GetTypeTag();

        Luau::TValue upvalue = closure.Uprefs()[index - 1];
        upvalue = upvalue.GetTypeTag() == Luau::LUA_TUPVAL
            ? Luau::UpVal(upvalue.GetValue<uintptr_t>(), &process).V()
            : upvalue;

        switch (tt) {
        case Luau::LUA_TNIL: {
            upvalue.SetTypeTag(tt);
            break;
        }
        case Luau::LUA_TBOOLEAN: {
            upvalue.SetTypeTag(tt);
            upvalue.SetValue<int>(array.GetValue<int>());
            break;
        }
        case Luau::LUA_TNUMBER: {
            upvalue.SetTypeTag(tt);
            upvalue.SetValue<double>(array.GetValue<double>());
            break;
        }
        case Luau::LUA_TVECTOR: {
            upvalue.SetTypeTag(tt);
            upvalue.SetValue<Math::Vector3>(array.GetValue<Math::Vector3>());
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
            upvalue.SetTypeTag(tt);
            upvalue.SetValue<uintptr_t>(array.GetValue<uintptr_t>());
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

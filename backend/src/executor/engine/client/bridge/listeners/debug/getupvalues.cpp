#include "getupvalues.h"
#include "client/common/string.h"

#include "client/bridge/bridge.h"
#include "client/bridge/stream.h"

#include "client/common/msgpack.h"
#include "client/common/math.h"

#include "client/memory/luau/typetag.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/closure.h"
#include "client/memory/luau/upval.h"

namespace Executor::Listeners {
    GetUpvalues::GetUpvalues(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string GetUpvalues::GetAction() const {
        return "getupvalues";
    }

    void GetUpvalues::Callback(const Message& data) {
        if (!data.Has("id")) return;

        auto stream = bridge.CreateStream(data.Get<std::string>("id"));
        Message response;

        if (!data.Has("closure")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        Luau::Closure closure(String::StringToAddress(data.Get<std::string>("closure")), &process);

        if (closure.IsC()) {
            response.Set("message", "lua function expected");
            response.Set("success", false);
            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        uint8_t nupvalues = closure.GetNUpvalues();

        response.Clear();
        response.Set("success", true);
        response.Set("size", static_cast<int>(nupvalues));

        stream->Send(response);

        if (nupvalues == 0) {
            bridge.CloseStream(stream->Id());
            return;
        }

        auto luau_response = stream->Receive();

        if (!luau_response) {
            bridge.CloseStream(stream->Id());
            return;
        }

        Luau::LuaTable placeholder(String::StringToAddress(luau_response.value().Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();

        Luau::TValue upvalues = closure.Uprefs();
         
        for (int i = 0; i < nupvalues; i++) {
            Luau::TValue tvalue = array[i];

            Luau::TValue upvalue = upvalues[i];
            upvalue = upvalue.GetTypeTag() == Luau::LUA_TUPVAL
                ? Luau::UpVal(upvalue.GetValue<uintptr_t>(), &process).V()
                : upvalue;

            int upvalue_tt = upvalue.GetTypeTag();

            switch (upvalue_tt) {
            case Luau::LUA_TNIL: {
                tvalue.SetTypeTag(upvalue_tt);
                break;
            }
            case Luau::LUA_TBOOLEAN: {
                tvalue.SetTypeTag(upvalue_tt);
                tvalue.SetValue<int>(upvalue.GetValue<int>());
                break;
            }
            case Luau::LUA_TNUMBER: {
                tvalue.SetTypeTag(upvalue_tt);
                tvalue.SetValue<double>(upvalue.GetValue<double>());
                break;
            }
            case Luau::LUA_TVECTOR: {
                tvalue.SetTypeTag(upvalue_tt);
                tvalue.SetValue<Math::Vector3>(upvalue.GetValue<Math::Vector3>());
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
                tvalue.SetTypeTag(upvalue_tt);
                tvalue.SetValue<uintptr_t>(upvalue.GetValue<uintptr_t>());
                break;
            }
            default: {
                break;
            }
            }
        }

        response.Clear();
        response.Set("success", true);

        stream->Send(response);
        bridge.CloseStream(stream->Id());
    }
}

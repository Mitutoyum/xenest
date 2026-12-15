#include "getstack.h"

#include "client/bridge/bridge.h"
#include "client/bridge/stream.h"

#include "client/common/string.h"
#include "client/common/math.h"

#include "client/memory/luau/typetag.h"
#include "client/memory/luau/luastate.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/closure.h"
#include "client/memory/luau/callinfo.h"

namespace Executor::Listeners {
    GetStack::GetStack(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string GetStack::GetAction() const {
        return "getstack";
    }

    void GetStack::Callback(const Message& data) {
        if (!data.Has("id")) return;

        auto stream = bridge.CreateStream(data.Get<std::string>("id"));
        Message response;

        if (!data.Has("thread") || !data.Has("closure") || !data.Has("level") || !data.Has("index")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        Luau::Closure closure(String::StringToAddress(data.Get<std::string>("closure")), &process);
        
        if (closure.IsC()) {
            response.Set("message", "stack level points to a C closure, Lua closure expected");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        Luau::LuaState thread(String::StringToAddress(data.Get<std::string>("thread")), &process);

        int level = data.Get<int>("level");

        Luau::CallInfo ci = thread.CI()[-level];

        if (!ci.IsValid()) {
            response.Set("message", "invalid call frame");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        Luau::Closure func(ci.Func().GetValue<uintptr_t>(), &process);

        if (func.Self() != closure.Self()) {
            response.Set("message", "invalid call frame");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        Luau::TValue base = ci.Base();
        Luau::TValue top = ci.Top();
        int size = (top.Self() - base.Self()) / 16;

        int index = data.Get<int>("index");
        if (index >= 1) {
            if (index > size) {
                response.Set("message", "index out of range");
                response.Set("success", false);

                stream->Send(response);
                bridge.CloseStream(stream->Id());
                return;
            }

            Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
            Luau::TValue array = placeholder.Array();

            Luau::TValue tvalue = base[index - 1];
            int tt = tvalue.GetTypeTag();

            switch (tt) {
            case Luau::LUA_TNIL: {
                array.SetTypeTag(tt);
                break;
            }
            case Luau::LUA_TBOOLEAN: {
                array.SetTypeTag(tt);
                array.SetValue<int>(tvalue.GetValue<int>());
                break;
            }
            case Luau::LUA_TNUMBER: {
                array.SetTypeTag(tt);
                array.SetValue<double>(tvalue.GetValue<double>());
                break;
            }
            case Luau::LUA_TVECTOR: {
                array.SetTypeTag(tt);
                array.SetValue<Math::Vector3>(tvalue.GetValue<Math::Vector3>());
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
                array.SetValue<uintptr_t>(tvalue.GetValue<uintptr_t>());
                break;
            }
            default: {
                break;
            }
            }
        }
        else {
            response.Clear();
            response.Set("success", true);
            response.Set("size", size);

            stream->Send(response);

            if (size == 0) {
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

            for (int i = 0; i < size; i++) {
                Luau::TValue tvalue = array[i];

                Luau::TValue base_tvalue = base[i];
                int base_tt = base_tvalue.GetTypeTag();

                switch (base_tt) {
                case Luau::LUA_TNIL: {
                    tvalue.SetTypeTag(base_tt);
                    break;
                }
                case Luau::LUA_TBOOLEAN: {
                    tvalue.SetTypeTag(base_tt);
                    tvalue.SetValue<int>(base_tvalue.GetValue<int>());
                    break;
                }
                case Luau::LUA_TNUMBER: {
                    tvalue.SetTypeTag(base_tt);
                    tvalue.SetValue<double>(base_tvalue.GetValue<double>());
                    break;
                }
                case Luau::LUA_TVECTOR: {
                    tvalue.SetTypeTag(base_tt);
                    tvalue.SetValue<Math::Vector3>(base_tvalue.GetValue<Math::Vector3>());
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
                    tvalue.SetTypeTag(base_tt);
                    tvalue.SetValue<uintptr_t>(base_tvalue.GetValue<uintptr_t>());
                    break;
                }
                default: {
                    break;
                }
                }
            }

        }

        response.Clear();
        response.Set("success", true);

        stream->Send(response);
        bridge.CloseStream(stream->Id());
    }
}

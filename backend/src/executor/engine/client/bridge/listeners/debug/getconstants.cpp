#include "getconstants.h"
#include "client/common/string.h"

#include "client/bridge/bridge.h"
#include "client/bridge/stream.h"

#include "client/common/msgpack.h"

#include "client/memory/luau/typetag.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/closure.h"
#include "client/memory/luau/proto.h"

namespace Executor::Listeners {
    GetConstants::GetConstants(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string GetConstants::GetAction() const {
        return "getconstants";
    }

    void GetConstants::Callback(const Message& data) {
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

        Luau::Proto proto = closure.GetP();
        int sizek = proto.SizeK();
        
        response.Clear();
        response.Set("success", true);
        response.Set("size", sizek);

        stream->Send(response);
        
        if (sizek == 0) {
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

        Luau::TValue k = proto.K();

        for (int i = 0; i < sizek; i++) {
            Luau::TValue tvalue = array[i];

            Luau::TValue constant = k[i];
            int tt = constant.GetTypeTag();

            switch (tt) {
            case Luau::LUA_TBOOLEAN: {
                tvalue.SetTypeTag(tt);
                tvalue.SetValue<int>(constant.GetValue<int>());
                break;
            }
            case Luau::LUA_TNUMBER: {
                tvalue.SetTypeTag(tt);
                tvalue.SetValue<double>(constant.GetValue<double>());
                break;
            }
            case Luau::LUA_TSTRING: {
                tvalue.SetTypeTag(tt);
                tvalue.SetValue<uintptr_t>(constant.GetValue<uintptr_t>());
                break;
            }
            default: {
                break;
            }
            }
        }

        stream->Notify();

        bridge.CloseStream(stream->Id());
    }
}

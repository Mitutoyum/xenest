#include "getprotos.h"
#include "client/common/string.h"

#include "client/bridge/bridge.h"
#include "client/bridge/stream.h"
#include "client/common/msgpack.h"

#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/proto.h"
#include "client/memory/luau/closure.h"

namespace Executor::Listeners {
    GetProtos::GetProtos(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string GetProtos::GetAction() const {
        return "getprotos";
    }

    void GetProtos::Callback(const Message& data) {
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
        int sizep = proto.SizeP();

        response.Clear();
        response.Set("success", true);
        response.Set("size", sizep);

        stream->Send(response);

        if (sizep == 0) {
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

        uintptr_t p = proto.P();

        for (int i = 0; i < sizep; i++) {
            Luau::Closure new_closure(array[i].GetValue<uintptr_t>(), &process);
            Luau::Proto child_proto(process.Read<uintptr_t>(p + i * 8), &process);

            new_closure.SetP(child_proto);
            new_closure.SetEnv(closure.GetEnv());
            new_closure.SetStackSize(child_proto.MaxStackSize());
        }


        response.Clear();
        response.Set("success", true);
    
        stream->Send(response);
        bridge.CloseStream(stream->Id());
    }
}

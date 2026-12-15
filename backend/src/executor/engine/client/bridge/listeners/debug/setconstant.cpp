#include "setconstant.h"
#include "client/common/string.h"

#include "client/bridge/bridge.h"
#include "client/common/msgpack.h"

#include "client/memory/luau/typetag.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/closure.h"
#include "client/memory/luau/proto.h"

namespace Executor::Listeners {
    SetConstant::SetConstant(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string SetConstant::GetAction() const {
        return "setconstant";
    }

    void SetConstant::Callback(const Message& data) {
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

        Luau::Proto proto = closure.GetP();

        int index = data.Get<int>("index");
        int sizek = proto.SizeK();

        if (index > sizek) {
            response.Set("message", "index out of range");
            bridge.Send(response);
            return;
        }

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();
        int tt = array.GetTypeTag();

        Luau::TValue k = proto.K();
        Luau::TValue constant = k[index - 1];

        switch (tt) {
        case Luau::LUA_TNIL:
            constant.SetTypeTag(tt);
            break;
        case Luau::LUA_TBOOLEAN: {
            constant.SetTypeTag(tt);
            constant.SetValue<int>(array.GetValue<int>());
            break;
        }
        case 
        Luau::LUA_TNUMBER: {
            constant.SetTypeTag(tt);
            constant.SetValue<double>(array.GetValue<double>());
            break;
        }
        case Luau::LUA_TSTRING: {
            constant.SetTypeTag(tt);
            constant.SetValue<uintptr_t>(array.GetValue<uintptr_t>());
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

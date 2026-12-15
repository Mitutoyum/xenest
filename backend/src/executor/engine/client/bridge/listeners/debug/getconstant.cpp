#include "getconstant.h"
#include "client/common/string.h"

#include "services/logger.h"

#include "client/bridge/bridge.h"
#include "client/common/msgpack.h"

#include "client/memory/luau/typetag.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/closure.h"
#include "client/memory/luau/proto.h"

namespace Executor::Listeners {
    GetConstant::GetConstant(Bridge& bridge, const Process& process, const Logger& logger) : bridge(bridge), process(process), logger(logger) {}

    std::string GetConstant::GetAction() const {
        return "getconstant";
    }

    void GetConstant::Callback(const Message& data) {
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

        Luau::Proto proto = closure.GetP();

        int index = data.Get<int>("index");
        int sizek = proto.SizeK();

        if (index > sizek) {
            response.Set("success", true);
            bridge.Send(response);
            return;
        }

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();

        Luau::TValue k = proto.K();
        Luau::TValue constant = k[index - 1];
        int tt = constant.GetTypeTag();

        switch (tt) {
        case Luau::LUA_TBOOLEAN: {
            array.SetTypeTag(tt);
            array.SetValue<int>(constant.GetValue<int>());
            break;
        }
        case Luau::LUA_TNUMBER: {
            array.SetTypeTag(tt);
            array.SetValue<double>(constant.GetValue<double>());
            break;
        }
        case Luau::LUA_TSTRING: {
            array.SetTypeTag(tt);
            array.SetValue<uintptr_t>(constant.GetValue<uintptr_t>());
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

#include "compareinstances.h"

#include "client/bridge/bridge.h"

#include "client/common/msgpack.h"
#include "client/common/string.h"

#include "client/memory/luau/udata.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"

namespace Executor::Listeners {
    CompareInstances::CompareInstances(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string CompareInstances::GetAction() const {
        return "compareinstances";
    }

    void CompareInstances::Callback(const Message& data) {
        if (!data.Has("id")) return;

        Message response;        
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if ((!data.Has("placeholder"))) {
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();

        Luau::Udata object1(array[0].GetValue<uintptr_t>(), &process);
        Luau::Udata object2(array[1].GetValue<uintptr_t>(), &process);

        response.Set("equal", object1.ReadData<uintptr_t>(0x0) == object2.ReadData<uintptr_t>(0x0));
        response.Set("success", true);
        bridge.Send(response);
    }
}
#include "iscclosure.h"
#include "client/common/string.h"

#include "client/bridge/bridge.h"
#include "client/common/msgpack.h"

#include "client/memory/luau/closure.h"

namespace Executor::Listeners {
    IsCClosure::IsCClosure(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string IsCClosure::GetAction() const {
        return "iscclosure";
    }

    void IsCClosure::Callback(const Message& data) {
        if (!data.Has("id")) return;

        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("closure")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);

            bridge.Send(response);
            return;
        }

        Luau::Closure closure(String::StringToAddress(data.Get<std::string>("closure")), &process);

        response.Set("iscclosure", closure.IsC());
        response.Set("success", true);

        bridge.Send(response);
    }
}

#include "sandbox_thread.h"

#include "services/logger.h"

#include "client/bridge/bridge.h"
#include "client/bridge/stream.h"
#include "client/common/string.h"

#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/typetag.h"
#include "client/memory/luau/luastate.h"

namespace Executor::Listeners {
    SandboxThread::SandboxThread(Bridge& bridge, const Process& process, const Logger& logger) : bridge(bridge), process(process), logger(logger) {}

    std::string SandboxThread::GetAction() const {
        return "sandbox_thread";
    }

    void SandboxThread::Callback(const Message& data) {
        Message response;
        response.Set("type", "response");

        if (data.Has("id"))
            response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("thread") || !data.Has("sandboxed_environment")) {
            if (data.Has("id")) {
                response.Set("message", "missing required fields");
                response.Set("success", false);
                bridge.Send(response);
            }

            return;
        }

        Luau::LuaState thread(String::StringToAddress(data.Get<std::string>("thread")), &process);
        Luau::LuaTable sandboxed_environment(String::StringToAddress(data.Get<std::string>("sandboxed_environment")), &process);

        thread.SetGT(sandboxed_environment);

        response.Set("success", true);
        bridge.Send(response);
    }
}
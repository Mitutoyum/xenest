#include "getloadedmodules.h"

#include "services/logger.h"

#include "client/bridge/bridge.h"
#include "client/bridge/stream.h"
#include "client/bridge/helpers/pushinstance.h"

#include "client/common/string.h"
#include "client/common/msgpack.h"

#include "client/memory/roblox/datamodel.h"
#include "client/memory/roblox/scriptcontext.h"
#include "client/memory/roblox/modulescript.h"
#include "client/memory/roblox/objectvalue.h"

#include "client/memory/luau/luastate.h"
#include "client/memory/luau/globalstate.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/luapage.h"
#include "client/memory/luau/udata.h"

namespace Executor::Listeners {
    GetLoadedModules::GetLoadedModules(Bridge& bridge, const Process& process, const Logger& logger) : bridge(bridge), process(process), logger(logger) {}

    std::string GetLoadedModules::GetAction() const {
        return "getloadedmodules";
    }

    void GetLoadedModules::Callback(const Message& data) {
        if (!data.Has("id")) return;

        auto stream = bridge.CreateStream(data.Get<std::string>("id"));
        Message response;

        Roblox::DataModel datamodel = Roblox::DataModel::Get(process);

        if (!datamodel.IsValid()) {
            response.Set("message", "DataModel not found");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        Roblox::ScriptContext scriptcontext = datamodel.FindFirstChildOfClass("ScriptContext");

        if (!scriptcontext.IsValid()) {
            response.Set("message", "ScriptContext not found");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        std::vector<Roblox::ModuleScript> loaded_modules = scriptcontext.LoadedModules(logger);
        std::vector<std::string> module_paths;
    
        for (const auto& module : loaded_modules) {
            module_paths.push_back(module.FullName());
        }

        std::string buffer = MsgPack::Serialize(module_paths);
        
        response.Set("size", buffer.size());
        response.Set("success", true);

        stream->Send(response);

        if (loaded_modules.size() == 0) {
            bridge.CloseStream(stream->Id());
            return;
        }

        auto luau_response = stream->Receive();

        if (!luau_response) {
            bridge.CloseStream(stream->Id());
            return;
        }
        
        process.WriteBuffer(String::StringToAddress(luau_response.value().Get<std::string>("placeholder")) + Offsets::LuauBuffer::Data, buffer.data(), buffer.size());

        stream->Notify();

        bridge.CloseStream(stream->Id());
    }
}
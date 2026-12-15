#include "getscriptbytecode.h"

#include "services/logger.h"

#include "client/bridge/bridge.h"
#include "client/bridge/stream.h"

#include "client/common/string.h"

#include "client/memory/roblox/modulescript.h"
#include "client/memory/roblox/localscript.h"

#include "client/memory/luau/luatable.h"
#include "client/memory/luau/udata.h"
#include "client/memory/luau/tvalue.h"

namespace Executor::Listeners {
    GetScriptBytecode::GetScriptBytecode(Bridge& bridge, const Process& process, Bytecoder& bytecoder, const Logger& logger) : bridge(bridge), process(process), bytecoder(bytecoder), logger(logger) {}

    std::string GetScriptBytecode::GetAction() const {
        return "getscriptbytecode";
    }

    void GetScriptBytecode::Callback(const Message& data) {
        if (!data.Has("id")) return;

        auto stream = bridge.CreateStream(data.Get<std::string>("id"));
        Message response;

        if (!data.Has("placeholder")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::Udata userdata(placeholder.Array().GetValue<uintptr_t>(), &process);
        Roblox::Instance script(userdata.ReadData<uintptr_t>(0x0), &process);

        std::string compressed_bytecode;

        if (script.ClassName() == "LocalScript") {
            Roblox::LocalScript localscript(script);
            compressed_bytecode = localscript.GetBytecode();
        }
        else if (script.ClassName() == "ModuleScript") {
            Roblox::ModuleScript modulescript(script);
            compressed_bytecode = modulescript.GetBytecode();
        }
        else {
            compressed_bytecode = "";
        };

        std::string bytecode;

        if (!compressed_bytecode.empty())
            bytecode = bytecoder.Decompress(compressed_bytecode);

        response.Set("size", bytecode.size());
        response.Set("success", true);

        stream->Send(response);

        if (bytecode.empty()) {
            bridge.CloseStream(stream->Id());
            return;
        }

        auto luau_response = stream->Receive();

        if (!luau_response) {
            bridge.CloseStream(stream->Id());
            return;
        }

        uintptr_t buffer = String::StringToAddress(luau_response.value().Get<std::string>("buffer"));

        process.WriteBuffer(buffer + Offsets::LuauBuffer::Data, bytecode.data(), bytecode.size());

        stream->Notify();
        
        bridge.CloseStream(stream->Id());
    }
}
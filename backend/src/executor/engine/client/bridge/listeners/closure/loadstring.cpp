#include "loadstring.h"

#include "services/logger.h"
#include <bytecoder/bytecoder.h>

#include "client/bridge/bridge.h"
#include "client/bridge/stream.h"

#include "client/common/string.h"

#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tstring.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/udata.h"

#include "client/memory/roblox/modulescript.h"

namespace Executor::Listeners {
    Loadstring::Loadstring(Bridge& bridge, const Process& process, Bytecoder& bytecoder, const Logger& logger) : bridge(bridge), process(process), bytecoder(bytecoder), logger(logger) {}

    std::string Loadstring::GetAction() const {
        return "loadstring";
    }

    void Loadstring::Callback(const Message& data) {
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
        Luau::TValue array = placeholder.Array();

        Luau::Udata userdata(array[0].GetValue<uintptr_t>(), &process);
        Roblox::ModuleScript module(userdata.ReadData<uintptr_t>(0x0), &process);

        Luau::TString tstring(array[1].GetValue<uintptr_t>(), &process);
        std::string source = tstring.Data();

        auto bytecode = bytecoder.Compile("return function(...)" + source + "\nend;");
    
        if (!bytecode) {
            response.Set("message", bytecode.error());
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        module.SetBytecode(bytecode.value());

        response.Set("success", true);

        stream->Send(response);

        stream->Wait();

        module.RevertBytecode();

        stream->Notify();

        bridge.CloseStream(stream->Id());
    }
}
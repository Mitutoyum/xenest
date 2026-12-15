#include "test.h"


#include "services/logger.h"

#include "client/bridge/bridge.h"
#include "client/common/string.h"


#include "client/memory/roblox/instance.h"
#include "client/memory/roblox/propertydescriptor.h"
#include "client/memory/roblox/fflagdatabank.h"
#include "client/memory/roblox/modulescript.h"

#include "client/memory/luau/luatable.h"
#include "client/memory/luau/luanode.h"
#include "client/memory/luau/udata.h"
#include "client/memory/luau/tkey.h"
#include "client/memory/luau/extraspace.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/luastate.h"
#include "client/memory/luau/typetag.h"

#include <Windows.h>
#include <TlHelp32.h>

namespace Executor::Listeners {
    namespace {
        size_t GetBaseSize(DWORD PID) {
            size_t base_size = 0;

            HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, PID);

            if (snapshot != INVALID_HANDLE_VALUE) {
                MODULEENTRY32 module_entry = { sizeof(module_entry) };
                if (Module32First(snapshot, &module_entry)) {
                    base_size = module_entry.modBaseSize;
                }
            }

            CloseHandle(snapshot);
            return base_size;
        }
    }

    Test::Test(Bridge& bridge, const Process& process, const Logger& logger) : bridge(bridge), process(process), logger(logger) {}

    std::string Test::GetAction() const {
        return "test";
    }

    void Test::Callback(const Message& data) {
        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("placeholder")) {
            response.Set("message", "missing required fields");
            response.Set("success", true);
            bridge.Send(response);
        }
         
         
        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);

        placeholder.Array().SetTypeTag(Luau::LUA_TLIGHTUSERDATA);
        placeholder.Array().SetValue<uintptr_t>(process.GetBaseAddress() + Offsets::Functions::PushInstance);

        response.Set("success", true);
        bridge.Send(response);
    }
}
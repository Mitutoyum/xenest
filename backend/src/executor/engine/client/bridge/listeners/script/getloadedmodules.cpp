#include "getloadedmodules.h"

#include "services/logger.h"

#include "client/bridge/bridge.h"
#include "client/bridge/stream.h"

#include "client/common/string.h"

#include "client/memory/roblox/datamodel.h"
#include "client/memory/roblox/scriptcontext.h"
#include "client/memory/roblox/modulescript.h"
#include "client/memory/roblox/objectvalue.h"

#include "client/memory/luau/luastate.h"
#include "client/memory/luau/globalstate.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/luapage.h"
#include "client/memory/luau/typetag.h"
#include "client/memory/luau/udata.h"

#include <unordered_set>

namespace Executor::Listeners {
    GetLoadedModules::GetLoadedModules(Bridge& bridge, const Process& process, const Logger& logger) : bridge(bridge), process(process), logger(logger) {}

    std::string GetLoadedModules::GetAction() const {
        return "getloadedmodules";
    }

    void GetLoadedModules::Callback(const Message& data) {
        if (!data.Has("id")) return;

        auto stream = bridge.CreateStream(data.Get<std::string>("id"));
        Message response;

        if (!data.Has("thread")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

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

        Luau::LuaState thread(String::StringToAddress(data.Get<std::string>("thread")), &process);

        std::unordered_set<uintptr_t> loaded_modules;
        for (const auto& module : scriptcontext.LoadedModules())
            loaded_modules.emplace(module.Self());

        if (loaded_modules.size() == 0) {
            response.Set("success", true);
            response.Set("size", 0);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }


        std::vector<uintptr_t> udatas;

        {
            Luau::GlobalState global = thread.Global();
            uintptr_t current_page = global.AllGCOPages().Self();

            size_t old_gcthresold = global.GetGCThresold();
            global.SetGCThresold(SIZE_MAX);

            while (current_page) {
                auto page = process.Read<Offsets::LuaPage>(current_page);

                uintptr_t data_offset = offsetof(Offsets::LuaPage, Data);
                uintptr_t data = current_page + data_offset;

                uintptr_t start = data + page.FreeNext + page.BlockSize;
                uintptr_t end = data + ((page.PageSize - data_offset) / page.BlockSize) * page.BlockSize;

                for (uintptr_t object = start; object != end; object += page.BlockSize) {
                    auto header = process.Read<Offsets::CommonHeader>(object);

                    if (header.TypeTag != Luau::LUA_TUSERDATA) continue;
                    if ((header.Marked & 11) == ((global.CurrentWhite() ^ 3) & 3)) continue;

                    Luau::Udata udata(object, &process);

                    uintptr_t instance = udata.ReadData<uintptr_t>(0x0);

                    if (!loaded_modules.contains(instance)) continue;

                    udatas.push_back(object);
                }

                current_page = page.ListNext;
            }

            global.SetGCThresold(old_gcthresold);
        }

        response.Set("success", true);
        response.Set("size", udatas.size());

        stream->Send(response);

        if (udatas.size() == 0) {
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

        for (int i = 0; i < udatas.size(); i++) {
            Luau::TValue tvalue = array[i];

            tvalue.SetTypeTag(Luau::LUA_TUSERDATA);
            tvalue.SetValue<uintptr_t>(udatas[i]);
        }

        stream->Notify();
        bridge.CloseStream(stream->Id());
    }
}
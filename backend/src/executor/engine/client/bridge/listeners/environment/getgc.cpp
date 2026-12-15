#include "getgc.h"

#include "services/logger.h"

#include "client/bridge/bridge.h"
#include "client/bridge/stream.h"

#include "client/common/string.h"

#include "client/memory/luau/typetag.h"
#include "client/memory/luau/luastate.h"
#include "client/memory/luau/globalstate.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/luapage.h"

#include <unordered_map>

namespace Executor::Listeners {
    GetGC::GetGC(Bridge& bridge, const Process& process, const Logger& logger) : bridge(bridge), process(process), logger(logger) {}

    std::string GetGC::GetAction() const {
        return "getgc";
    }

    void GetGC::Callback(const Message& data) {
        if (!data.Has("id")) return;

        auto stream = bridge.CreateStream(data.Get<std::string>("id"));
        Message response;

        if (!data.Has("thread") || !data.Has("include_tables")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        Luau::LuaState thread(String::StringToAddress(data.Get<std::string>("thread")), &process);
        bool include_tables = data.Get<bool>("include_tables");

        std::vector<std::pair<uint8_t, uintptr_t>> objects;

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

                    if (!(header.TypeTag == Luau::LUA_TFUNCTION ||
                        header.TypeTag == Luau::LUA_TUSERDATA ||
                        (include_tables && header.TypeTag == Luau::LUA_TTABLE)))
                    {
                        continue;
                    }

                    if ((header.Marked & 11) == ((global.CurrentWhite() ^ 3) & 3)) continue;

                    objects.push_back({ header.TypeTag, object });
                }

                current_page = page.ListNext;
            }

            global.SetGCThresold(old_gcthresold);
        }

        response.Clear();
        response.Set("success", true);
        response.Set("size", objects.size());

        stream->Send(response);

        if (objects.size() == 0) {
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

        for (int i = 0; i < objects.size(); i++) {
            Luau::TValue tvalue = array[i];

            tvalue.SetTypeTag(objects[i].first);
            tvalue.SetValue<uintptr_t>(objects[i].second);
        }

        response.Clear();
        response.Set("success", true);

        stream->Send(response);
        bridge.CloseStream(stream->Id());
    }
}

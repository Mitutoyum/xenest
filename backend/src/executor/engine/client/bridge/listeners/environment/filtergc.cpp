#include "filtergc.h"

#include "services/logger.h"

#include "client/container.h"
#include "client/bridge/bridge.h" 
#include "client/bridge/stream.h"

#include "client/common/math.h"
#include "client/common/string.h"
#include "client/common/cryptography.h"

#include "client/memory/luau/luastate.h"
#include "client/memory/luau/globalstate.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/closure.h"
#include "client/memory/luau/proto.h"
#include "client/memory/luau/typetag.h"
#include "client/memory/luau/upval.h"
#include "client/memory/luau/typetag.h"
#include "client/memory/luau/extraspace.h"
#include "client/memory/luau/extraspace.h"
#include "client/memory/luau/luanode.h"
#include "client/memory/luau/tstring.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/tkey.h"
#include "client/memory/luau/luapage.h"

#include <vector>
#include <unordered_set>

namespace Executor::Listeners {
    FilterGC::FilterGC(Bridge& bridge, const Process& process, const Container& container, const Logger& logger) : bridge(bridge), process(process), container(container), logger(logger) {}

    std::string FilterGC::GetAction() const {
        return "filtergc";
    }

    void FilterGC::Callback(const Message& data) {
        if (!data.Has("id")) return;

        auto stream = bridge.CreateStream(data.Get<std::string>("id"));
        Message response;

        if (!data.Has("thread") || !data.Has("filter_type")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        Luau::LuaState thread(String::StringToAddress(data.Get<std::string>("thread")), &process);
        std::string filter_type = data.Get<std::string>("filter_type");

        // std::unordered_set<uintptr_t> exclude_list;

        // if (data.Has("exclude_list")) {
        //     for (const auto& address : data.Get<std::vector<std::string>>("exclude"))
        //         exclude_list.insert(String::StringToAddress(address));
        // }

        if (filter_type != "function" && filter_type != "table") {
            response.Set("message", "unsupported filter type");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        std::vector<std::pair<uint8_t, uintptr_t>> objects;

        {
            uint8_t expected_type = filter_type == "function" ? Luau::LUA_TFUNCTION : Luau::LUA_TTABLE;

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

                    if (header.TypeTag != expected_type) continue;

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

#include "getproto.h"

#include "client/bridge/bridge.h"
#include "client/bridge/stream.h"

#include "client/common/msgpack.h"
#include "client/common/string.h"

#include "client/memory/luau/typetag.h"
#include "client/memory/luau/luastate.h"
#include "client/memory/luau/globalstate.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/luapage.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/proto.h"
#include "client/memory/luau/closure.h"

namespace Executor::Listeners {
    GetProto::GetProto(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string GetProto::GetAction() const {
        return "getproto";
    }

    void GetProto::Callback(const Message& data) {
        if (!data.Has("id")) return;

        auto stream = bridge.CreateStream(data.Get<std::string>("id"));
        Message response;

        if (!data.Has("closure") || !data.Has("index") || !data.Has("activated")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        Luau::Closure closure(String::StringToAddress(data.Get<std::string>("closure")), &process);

        if (closure.IsC()) {
            response.Set("message", "lua function expected");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        Luau::Proto proto = closure.GetP();

        int index = data.Get<int>("index");
        int sizep = proto.SizeP();

        if (index > sizep) {
            response.Set("message", "index out of range");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        uintptr_t p = proto.P();
        Luau::Proto child_proto(process.Read<uintptr_t>(p + (index - 1) * 8), &process);

        bool activated = data.Get<bool>("activated");
        if (!activated) {
            Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
            Luau::TValue array = placeholder.Array();

            Luau::Closure new_closure(array.GetValue<uintptr_t>(), &process);
            new_closure.SetNUpvalues(0);
            new_closure.SetEnv(closure.GetEnv());
            new_closure.SetP(child_proto);
        }
        else {
            Luau::LuaState thread(String::StringToAddress(data.Get<std::string>("thread")), &process);
            Luau::GlobalState global = thread.Global();

            std::vector<uintptr_t> closures;

            {
                uintptr_t current_page = global.AllGCOPages().Self();
                uint8_t currentwhite = global.CurrentWhite();

                size_t old_gcthresold = global.GetGCThresold();
                global.SetGCThresold(SIZE_MAX);

                while (current_page) {
                    auto page = process.Read<Offsets::LuaPage>(current_page);

                    uintptr_t data_offset = offsetof(Offsets::LuaPage, Data);
                    uintptr_t data = current_page + data_offset;

                    uintptr_t start = data + page.FreeNext + page.BlockSize;
                    uintptr_t end = data + ((page.PageSize - data_offset) / page.BlockSize) * page.BlockSize;

                    for (uintptr_t gco = start; gco != end; gco += page.BlockSize) {
                        auto commonheader = process.Read<Offsets::CommonHeader>(gco);

                        if (commonheader.TypeTag != Luau::LUA_TFUNCTION) continue;
                        if ((commonheader.Marked & 11) == ((currentwhite ^ 3) & 3)) continue;

                        Luau::Closure function(gco, &process);

                        if (function.IsC() || function.GetP().Self() != child_proto.Self())
                            continue;

                        closures.push_back(gco);
                    }

                    current_page = page.ListNext;
                }

                global.SetGCThresold(old_gcthresold);
            }

            response.Clear();
            response.Set("success", true);
            response.Set("size", closures.size());
    
            stream->Send(response);

            if (closures.size() == 0) {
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

            for (int i = 0; i < closures.size(); i++) {
                Luau::TValue tvalue = array[i];
                
                tvalue.SetTypeTag(Luau::LUA_TFUNCTION);
                tvalue.SetValue<uintptr_t>(closures[i]);
            }
        }

        response.Clear();
        response.Set("success", true);

        stream->Send(response);
        bridge.CloseStream(stream->Id());
    }
}
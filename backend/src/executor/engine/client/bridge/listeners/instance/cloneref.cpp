#include "cloneref.h"

#include "services/logger.h"

#include "client/bridge/bridge.h"
#include "client/bridge/stream.h"
#include "client/common/msgpack.h"
#include "client/common/string.h"

#include "client/memory/luau/typetag.h"
#include "client/memory/luau/udata.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/luastate.h"
#include "client/memory/luau/luanode.h"
#include "client/memory/luau/globalstate.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/tkey.h"

namespace Executor::Listeners {
    CloneRef::CloneRef(Bridge& bridge, const Process& process, const Logger& logger) : bridge(bridge), process(process), logger(logger) {}

    std::string CloneRef::GetAction() const {
        return "cloneref";
    }

    void CloneRef::Callback(const Message& data) {
        if (!data.Has("id")) return;

        auto stream = bridge.CreateStream(data.Get<std::string>("id"));
        Message response;

        if (!data.Has("thread") || !data.Has("placeholder")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        Luau::LuaState thread(String::StringToAddress(data.Get<std::string>("thread")), &process);
        Luau::LuaTable registry(thread.Global().Registry().GetValue<uintptr_t>(), &process);

        Luau::LuaTable pushtable;

		{
			int sizenode = 1 << registry.LSizeNode();
			Luau::LuaNode nodes = registry.Node();

			for (int i = 0; i < sizenode; i++) {
				Luau::LuaNode node = nodes[i];
				Luau::TKey key = node.Key();

				if (key.GetTypeTag() != Luau::LUA_TLIGHTUSERDATA) continue;

				if (key.GetValue<uintptr_t>() == (process.GetBaseAddress() + Offsets::Functions::PushInstance)) {
					pushtable = Luau::LuaTable(node.Val().GetValue<uintptr_t>(), &process);
					break;
				}
			}
		}

        if (!pushtable.IsValid()) {
            response.Set("message", "push table missing");
            response.Set("success", false);

            stream->Send(response);
            bridge.CloseStream(stream->Id());
            return;
        }

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();

        array.SetValue<uintptr_t>(pushtable.Self());
        array.SetTypeTag(Luau::LUA_TTABLE);
        
        response.Set("success", true);

        stream->Send(response);
        bridge.CloseStream(stream->Id());
    }
}

#include "get_pushtable.h"

#include "client/bridge/bridge.h"
#include "client/common/string.h"

#include "client/memory/luau/luatable.h"
#include "client/memory/luau/luastate.h"
#include "client/memory/luau/globalstate.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/tkey.h"
#include "client/memory/luau/typetag.h"
#include "client/memory/luau/luanode.h"

namespace Executor::Listeners {
    GetPushTable::GetPushTable(Bridge& bridge, const Process& process) : bridge(bridge), process(process) {}

    std::string GetPushTable::GetAction() const {
        return "get_pushtable";
    }

    void GetPushTable::Callback(const Message& data) {
        Message response;
        response.Set("type", "response");
        response.Set("id", data.Get<std::string>("id"));

        if (!data.Has("thread") || !data.Has("placeholder")) {
            response.Set("message", "missing required fields");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::LuaState thread(String::StringToAddress(data.Get<std::string>("thread")), &process);
        Luau::LuaTable pushtable;

		{
            Luau::LuaTable registry(thread.Global().Registry().GetValue<uintptr_t>(), &process);

			int sizenode = 1 << registry.LSizeNode();
			Luau::LuaNode nodes = registry.Node();

			for (int i = 0; i < sizenode; i++) {
				Luau::LuaNode node = nodes[i];
				Luau::TKey key = node.Key();

				if (key.GetTypeTag() != Luau::LUA_TLIGHTUSERDATA) continue;

				if (key.GetValue<uintptr_t>() == (process.GetBaseAddress() + Offsets::Functions::PushInstance)) {
                    auto header = process.Read<Offsets::CommonHeader>(node.Val().GetValue<uintptr_t>());

                    if (header.TypeTag != Luau::LUA_TTABLE)
                        continue;

					pushtable = Luau::LuaTable(node.Val().GetValue<uintptr_t>(), &process);
					break;
				}
			}
		}

        if (!pushtable.IsValid()) {
            response.Set("message", "failed to find push table");
            response.Set("success", false);
            bridge.Send(response);
            return;
        }

        Luau::LuaTable placeholder(String::StringToAddress(data.Get<std::string>("placeholder")), &process);
        Luau::TValue array = placeholder.Array();

        array.SetValue<uintptr_t>(pushtable.Self());
        array.SetTypeTag(Luau::LUA_TTABLE);
        
        response.Set("success", true);
        bridge.Send(response);
    }
}
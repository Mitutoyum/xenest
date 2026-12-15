#pragma once

#include <string>
#include <expected>

#include "services/logger.h"

#include "client/bridge/bridge.h"
#include "client/bridge/stream.h"
#include "client/process.h"
#include "client/common/string.h"

#include "client/memory/roblox/instance.h"

#include "client/memory/luau/typetag.h"
#include "client/memory/luau/globalstate.h"
#include "client/memory/luau/luastate.h"
#include "client/memory/luau/luatable.h"
#include "client/memory/luau/luanode.h"
#include "client/memory/luau/tvalue.h"
#include "client/memory/luau/tstring.h"
#include "client/memory/luau/tkey.h"
#include "client/memory/luau/udata.h"

namespace Executor::Luau {	
	template <typename T>
	std::expected<std::vector<Udata>, std::string> PushInstance(
		Bridge& bridge,
		const Process& process,
		LuaState thread,
		const std::vector<T>& instances,
		bool insert_to_pushtable = true
	) {
		if (instances.empty())
			return {};

		GlobalState global = thread.Global();
		LuaTable registry(global.Registry().GetValue<uintptr_t>(), &process);

		LuaTable pushtable;

		{
			int sizenode = 1 << registry.LSizeNode();
			LuaNode nodes = registry.Node();

			for (int i = 0; i < sizenode; i++) {
				LuaNode node = nodes[i];
				TKey key = node.Key();

				if (key.GetTypeTag() != Luau::LUA_TLIGHTUSERDATA) continue;

				if (key.GetValue<uintptr_t>() == (process.GetBaseAddress() + Offsets::Functions::PushInstance)) {
					pushtable = LuaTable(node.Val().GetValue<uintptr_t>(), &process);
					break;
				}
			}
		}

		if (!pushtable.IsValid())
			return std::unexpected("failed to find push table");

		std::vector<Udata> results(instances.size());
		std::vector<std::pair<int, T>> missing_instances;

		{
			int sizenode = 1 << pushtable.LSizeNode();
			LuaNode nodes = pushtable.Node();

			std::unordered_map<uintptr_t, uintptr_t> pushed_instances;

			for (int i = 0; i < sizenode; i++) {
				LuaNode node = nodes[i];
				TKey key = node.Key();

				if (key.GetTypeTag() != Luau::LUA_TLIGHTUSERDATA)
					continue;

				pushed_instances.emplace(
					key.GetValue<uintptr_t>(),
					node.Val().GetValue<uintptr_t>()
				);
			}

			for (int i = 0; i < instances.size(); i++) {
				auto it = pushed_instances.find(instances[i].Self());

				if (it == pushed_instances.end()) {
					missing_instances.emplace_back(i, instances[i]);
					continue;
				}

				results[i] = Udata(it->second, &process);
			}
		}

		if (missing_instances.empty())
			return results;

		auto stream = bridge.CreateStream();
		Message request;

		request.Set("action", "pushinstance");
		request.Set("amount", missing_instances.size());
		request.Set("insert_to_pushtable", insert_to_pushtable);

		stream->Send(request);

		auto response = stream->Receive();
	
		if (!response) {
			bridge.CloseStream(stream->Id());
			return std::unexpected(response.error());
		}

		LuaTable userdatas(String::StringToAddress(response.value().Get<std::string>("userdatas")), &process);
		
		if (userdatas.SizeArray() != missing_instances.size()) {
			bridge.CloseStream(stream->Id());
			return std::unexpected("userdata count mismatch");
		}

		LuaTable placeholder(String::StringToAddress(response.value().Get<std::string>("placeholder")), &process);
		TValue array = placeholder.Array();

		array.SetValue<uintptr_t>(registry.Self());
		array.SetTypeTag(Luau::LUA_TTABLE);

		if (insert_to_pushtable) {
			array[1].SetValue<uintptr_t>(pushtable.Self());
			array[1].SetTypeTag(Luau::LUA_TTABLE);
		}

		stream->Notify();

		response = stream->Receive();
	
		if (!response)
			return std::unexpected(response.error());

		if (!response.value().Get<bool>("success"))
			return std::unexpected(response.value().Get<std::string>("message"));

		uintptr_t metatable = String::StringToAddress(response.value().Get<std::string>("metatable"));

		std::vector<LuaNode> instance_nodes;

		if (insert_to_pushtable) {
			std::string prefix = stream->Id() + "_";

			int sizenode = 1 << pushtable.LSizeNode();
			LuaNode nodes = pushtable.Node();

			for (int i = 0; i < sizenode; i++) {
				LuaNode node = nodes[i];
				TKey key = node.Key();

				if (key.GetTypeTag() != Luau::LUA_TSTRING)
					continue;

				if (TString(key.GetValue<uintptr_t>(), &process).Data().starts_with(prefix))
					instance_nodes.push_back(node);
			}

			if (instance_nodes.size() < missing_instances.size())
				return std::unexpected("not enough instance nodes");
		}

		uint8_t instance_tag = process.Read<uint8_t>(process.GetBaseAddress() + Offsets::Constants::InstanceTag);

		TValue userdata_array = userdatas.Array();
		for (int i = 0; i < userdatas.SizeArray(); i++) {
			Udata userdata(userdata_array[i].GetValue<uintptr_t>(), &process);

			userdata.SetTag(instance_tag);
			userdata.SetLen(16);
			userdata.SetMetatable(metatable);
			userdata.WriteData(0x0, missing_instances[i].second.Self());
			userdata.WriteData(0x8, 0);

			results[missing_instances[i].first] = userdata;

			if (insert_to_pushtable) {
				LuaNode& instance_node = instance_nodes[i];

				if (!instance_node.IsValid()) {
					return std::unexpected("failed to find instance node");
				}

				instance_node.Key().SetTypeTag(Luau::LUA_TLIGHTUSERDATA);
				instance_node.Key().SetValue<uintptr_t>(missing_instances[i].second.Self());

				instance_node.Val().SetValue<uintptr_t>(userdata.Self());
				instance_node.Val().SetTypeTag(Luau::LUA_TUSERDATA);
			}
		}

		return results;
	}
}
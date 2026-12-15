#include "luanode.h"
#include "tkey.h"
#include "tvalue.h"

#include "client/memory/offsets.h"

namespace Executor::Luau {
	TKey LuaNode::Key() const {
		return TKey(address + Offsets::LuaNode::Key, process);
	}

	TValue LuaNode::Val() const {
		return TValue(address + Offsets::LuaNode::Value, process);
	}
}
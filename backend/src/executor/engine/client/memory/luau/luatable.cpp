#include "luatable.h"
#include "luanode.h"
#include "tvalue.h"

#include "client/memory/offsets.h"

namespace Executor::Luau {
	LuaNode LuaTable::Node() const {
		return LuaNode(ReadFrom<uintptr_t>(Offsets::LuaTable::Node), process);
	}

	TValue LuaTable::Array() const {
		return TValue(ReadFrom<uintptr_t>(Offsets::LuaTable::Array), process);
	}

	uint8_t LuaTable::LSizeNode() const {
		return ReadFrom<uint8_t>(Offsets::LuaTable::LSizeNode);
	}

	int LuaTable::SizeArray() const {
		return ReadFrom<int>(Offsets::LuaTable::SizeArray);
	}

	bool LuaTable::GetReadOnly() const {
		return ReadFrom<uint8_t>(Offsets::LuaTable::ReadOnly) != 0;
	}

	void LuaTable::SetReadOnly(bool state) const {
		WriteTo<uint8_t>(
			Offsets::LuaTable::ReadOnly,
			state ? 1 : 0
		);
	}

	bool LuaTable::GetSafeEnv() const {
		return ReadFrom<uint8_t>(Offsets::LuaTable::ReadOnly) != 0;
	}

	void LuaTable::SetSafeEnv(bool state) const {
		WriteTo<uint8_t>(
			Offsets::LuaTable::ReadOnly,
			state ? 1 : 0
		);
	}

	LuaTable LuaTable::GetMetatable() const {
		return LuaTable(ReadFrom<uintptr_t>(Offsets::LuaTable::Metatable), process);
	}

	void LuaTable::SetMetatable(uintptr_t metatable) const {
		WriteTo<uintptr_t>(Offsets::LuaTable::Metatable, metatable);
	}

	void LuaTable::SetMetatable(LuaTable metatable) const {
		SetMetatable(metatable.Self());
	}
}
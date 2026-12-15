#include "luauclass.h"
#include "luatable.h"

#include "client/memory/offsets.h"

namespace Executor::Luau {
	LuaTable LuauClass::GetInstanceMetatable() const {
		return LuaTable(ReadFrom<uintptr_t>(Offsets::LuauClass::InstanceMetatable), process);
	}

    void LuauClass::SetInstanceMetatable(uintptr_t metatable) const {
        WriteTo<uintptr_t>(Offsets::LuauClass::InstanceMetatable, metatable);
    }

    void LuauClass::SetInstanceMetatable(LuaTable metatable) const {
        SetInstanceMetatable(metatable.Self());
    }
}
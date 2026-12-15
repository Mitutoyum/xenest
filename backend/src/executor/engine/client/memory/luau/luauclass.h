#pragma once

#include "client/memory/remote_object.h"

namespace Executor::Luau {
    class LuaTable;

	class LuauClass : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		LuaTable GetInstanceMetatable() const;
        void SetInstanceMetatable(uintptr_t metatable) const;
		void SetInstanceMetatable(LuaTable metatable) const;
	};
}
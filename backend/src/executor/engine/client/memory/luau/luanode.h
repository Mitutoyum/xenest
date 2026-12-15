#pragma once

#include "client/memory/remote_object.h"

namespace Executor::Luau {
	class TKey;
	class TValue;

	class LuaNode : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		TKey Key() const;
		TValue Val() const;

		LuaNode operator[](int index) {
			return LuaNode(address + index * 32, process);
		}
	};
}
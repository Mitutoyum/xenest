#pragma once

#include "client/memory/remote_object.h"

namespace Executor::Luau {
	class TValue;
	class LuaNode;

	class LuaTable : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		TValue Array() const;
		LuaNode Node() const;
		
		uint8_t LSizeNode() const;
		int SizeArray() const;

		bool GetReadOnly() const;
		void SetReadOnly(bool state) const;

		bool GetSafeEnv() const;
		void SetSafeEnv(bool state) const;

		LuaTable GetMetatable() const;
		void SetMetatable(uintptr_t value) const;
		void SetMetatable(LuaTable value) const;
	};
}
#pragma once

#include "client/memory/offsets.h"
#include "client/memory/remote_object.h"

namespace Executor::Luau {
	class LuaTable;

	class Udata : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		uint8_t GetTag() const;
		void SetTag(uint8_t tag) const;

		int GetLen() const;
		void SetLen(int len) const;

		LuaTable GetMetatable() const;
		void SetMetatable(uintptr_t value) const;
		void SetMetatable(LuaTable value) const;

		template <typename T>
		void WriteData(uintptr_t offset, T value) const {
			WriteTo<T>(Offsets::Udata::Data + offset, value);
		}

		template <typename T>
		T ReadData(uintptr_t offset) const {
			return ReadFrom<T>(Offsets::Udata::Data + offset);
		}
	};
}
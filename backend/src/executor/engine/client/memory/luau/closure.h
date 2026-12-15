#pragma once

#include "client/memory/remote_object.h"

namespace Executor::Luau {
	class LuaTable;
	class TValue;
	class Proto;

	class Closure : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		bool IsC() const;

		LuaTable GetEnv() const;
		void SetEnv(uintptr_t env) const;
		void SetEnv(LuaTable env) const;

		void SetP(Proto p) const;
		void SetP(uintptr_t p) const;
		Proto GetP() const;

		void SetF(uintptr_t f) const;
		uintptr_t GetF() const;

		uint8_t GetNUpvalues() const;
		void SetNUpvalues(uint8_t nupvalues) const;

		uint8_t GetStackSize() const;
		void SetStackSize(uint8_t stacksize) const;

		TValue Upvals() const;
		TValue Uprefs() const;
		std::string DebugName() const;
	};
}
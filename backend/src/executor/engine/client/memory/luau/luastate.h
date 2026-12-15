#pragma once

#include "client/memory/remote_object.h"

namespace Executor::Luau {
	class GlobalState;
	class ExtraSpace;
	class TString;
	class LuaTable;
	class CallInfo;

	class LuaState : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		

		GlobalState Global() const;
		ExtraSpace UserData() const;
		TString Namecall() const;

		LuaTable GetGT() const;
		void SetGT(LuaTable gt) const;
		void SetGT(uintptr_t gt) const;

		CallInfo CI() const;
		CallInfo BaseCI() const;
	};
}
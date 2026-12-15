#include "luastate.h"
#include "extraspace.h"
#include "globalstate.h"
#include "tstring.h"
#include "luatable.h"
#include "callinfo.h"

#include "client/memory/offsets.h"

namespace Executor::Luau {
	GlobalState LuaState::Global() const {
		return GlobalState(ReadFrom<uintptr_t>(Offsets::LuaState::Global), process);
	}

	ExtraSpace LuaState::UserData() const {
		return ExtraSpace(ReadFrom<uintptr_t>(Offsets::LuaState::UserData), process);
	}

	TString LuaState::Namecall() const {
		return TString(ReadFrom<uintptr_t>(Offsets::LuaState::Namecall), process);
	}

	LuaTable LuaState::GetGT() const {
		return LuaTable(ReadFrom<uintptr_t>(Offsets::LuaState::GT), process);
	}

	void LuaState::SetGT(LuaTable gt) const {
		SetGT(gt.Self());
	}

	void LuaState::SetGT(uintptr_t gt) const {
		WriteTo<uintptr_t>(Offsets::LuaState::GT, gt);
	}

	CallInfo LuaState::CI() const {
		return CallInfo(ReadFrom<uintptr_t>(Offsets::LuaState::CI), process);
	}

	CallInfo LuaState::BaseCI() const {
		return CallInfo(ReadFrom<uintptr_t>(Offsets::LuaState::BaseCI), process);
	}
}
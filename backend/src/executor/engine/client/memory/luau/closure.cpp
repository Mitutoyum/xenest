#include "luatable.h"
#include "closure.h"
#include "tstring.h"
#include "tvalue.h"
#include "proto.h"

#include "client/memory/offsets.h"

namespace Executor::Luau {
	bool Closure::IsC() const {
		return ReadFrom<uint8_t>(Offsets::Closure::IsC) != 0;
	}

	LuaTable Closure::GetEnv() const {
		return LuaTable(ReadFrom<uintptr_t>(Offsets::Closure::Env), process);
	}

	void Closure::SetEnv(uintptr_t env) const {
		WriteTo<uintptr_t>(Offsets::Closure::Env, env);
	}

	void Closure::SetEnv(LuaTable env) const {
		SetEnv(env.Self());
	}

	Proto Closure::GetP() const {
		return Proto(ReadFrom<uintptr_t>(Offsets::Closure::P), process);
	}

	void Closure::SetP(uintptr_t p) const {
		WriteTo<uintptr_t>(Offsets::Closure::P, p);
	}

	void Closure::SetP(Proto p) const {
		SetP(p.Self());
	}

	void Closure::SetF(uintptr_t f) const {
		WriteTo<uintptr_t>(Offsets::Closure::F, f);
	}

	uintptr_t Closure::GetF() const {
		return ReadFrom<uintptr_t>(Offsets::Closure::F);
	}

	uint8_t Closure::GetNUpvalues() const {
		return ReadFrom<uint8_t>(Offsets::Closure::NUpvalues);
	}

	void Closure::SetNUpvalues(uint8_t nupvalues) const {
		WriteTo<uint8_t>(Offsets::Closure::NUpvalues, nupvalues);
	}

	uint8_t Closure::GetStackSize() const {
		return ReadFrom<uint8_t>(Offsets::Closure::StackSize);
	}

	void Closure::SetStackSize(uint8_t stacksize) const {
		WriteTo<uint8_t>(Offsets::Closure::StackSize, stacksize);

	}

	TValue Closure::Upvals() const {
		return TValue(address + Offsets::Closure::Upvals, process);
	}

	TValue Closure::Uprefs() const {
		return TValue(address + Offsets::Closure::Uprefs, process);
	}

	std::string Closure::DebugName() const {
		return TString(ReadFrom<uintptr_t>(Offsets::Closure::DebugName), process).Data();
	}
}
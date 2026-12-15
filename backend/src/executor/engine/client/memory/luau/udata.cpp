#include "luatable.h"
#include "udata.h"

#include "client/memory/offsets.h"
#include "client/memory/encryptions.h"

namespace Executor::Luau {

	uint8_t Udata::GetTag() const {
		return ReadFrom<uint8_t>(Offsets::Udata::Tag);
	}

	void Udata::SetTag(uint8_t tag) const {
		WriteTo<uint8_t>(Offsets::Udata::Tag, tag);
	}

	int Udata::GetLen() const {
		return ReadFrom<int>(Offsets::Udata::Len);
	}

	void Udata::SetLen(int len) const {
		WriteTo<int>(Offsets::Udata::Len, len);
	}

	LuaTable Udata::GetMetatable() const {
		return LuaTable(ReadEncryptedFrom<uintptr_t>(Offsets::Udata::Metatable, Encryptions::Udata::METATABLE_ENC), process);
	}

	void Udata::SetMetatable(uintptr_t metatable) const {
		WriteEncryptedTo<uintptr_t>(Offsets::Udata::Metatable, metatable, Encryptions::Udata::METATABLE_ENC);
	}

	void Udata::SetMetatable(LuaTable metatable) const {
		SetMetatable(metatable.Self());
	}
}
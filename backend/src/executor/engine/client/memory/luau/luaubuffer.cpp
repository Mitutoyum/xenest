#include "luaubuffer.h"

#include "client/memory/offsets.h"

namespace Executor::Luau {
	int LuauBuffer::GetLen() const {
		return ReadFrom<int>(Offsets::LuauBuffer::Len);
	}

	void LuauBuffer::SetLen(int len) const {
		WriteTo<int>(Offsets::LuauBuffer::Len, len);
	}
}
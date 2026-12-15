#include "luauobject.h"
#include "luauclass.h"

#include "client/memory/offsets.h"

namespace Executor::Luau {
	LuauClass LuauObject::GetLClass() const {
		return LuauClass(ReadFrom<uintptr_t>(Offsets::LuauObject::LClass), process);
	}
}
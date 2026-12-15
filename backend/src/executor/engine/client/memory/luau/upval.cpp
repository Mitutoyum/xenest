#include "upval.h"
#include "tvalue.h"

namespace Executor::Luau {
	TValue UpVal::V() const {
		return TValue(ReadFrom<uintptr_t>(Offsets::UpVal::V), process);
	}
}
#include "callinfo.h"
#include "tvalue.h"

namespace Executor::Luau {

	TValue CallInfo::Func() const {
		return TValue(ReadFrom<uintptr_t>(Offsets::CallInfo::Func), process);
	}

	TValue CallInfo::Base() const {
		return TValue(ReadFrom<uintptr_t>(Offsets::CallInfo::Base), process);
	}

	TValue CallInfo::Top() const {
		return TValue(ReadFrom<uintptr_t>(Offsets::CallInfo::Top), process);
	}
}
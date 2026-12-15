#include "luatable.h"
#include "tvalue.h"

#include "client/memory/offsets.h"

namespace Executor::Luau {
	int TValue::GetTypeTag() const {
		return ReadFrom<int>(Offsets::TValue::TypeTag);
	}

	void TValue::SetTypeTag(int tt) const {
		WriteTo<int>(Offsets::TValue::TypeTag, tt);
	}

	Extra TValue::GetExtra() const {
		return ReadFrom<Extra>(Offsets::TValue::Extra);
	}
}
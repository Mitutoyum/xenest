#include "objectvalue.h"

#include "client/memory/offsets.h"

namespace Executor::Roblox {
	ObjectValue::ObjectValue(const Instance& instance) : Instance(instance) {}

	Instance ObjectValue::GetValue() const {
		return Instance(ReadFrom<uintptr_t>(Offsets::ValueBase::Value), process);
	}

	void ObjectValue::SetValue(uintptr_t value) const {
		WriteTo<uintptr_t>(Offsets::ValueBase::Value, value);
	}
}
#include "stringvalue.h"
#include "client/memory/offsets.h"

namespace Executor::Roblox {
	StringValue::StringValue(const Instance& instance)
		: Instance(instance) {
	}

	std::string StringValue::Value() const {
		return process->Read<std::string>(address + Offsets::ValueBase::Value);
	}
}
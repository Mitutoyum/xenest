#pragma once

#include "instance.h"

namespace Executor::Roblox {
	class ObjectValue : public Instance {
	public:
		using Instance::Instance;
		ObjectValue(const Instance& instance);

		Instance GetValue() const;
		void SetValue(uintptr_t value) const;
	};
}
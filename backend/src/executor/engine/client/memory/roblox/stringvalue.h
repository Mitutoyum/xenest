#pragma once

#include "instance.h"

namespace Executor::Roblox {
	class StringValue : public Instance {
	public:
		using Instance::Instance;
		StringValue(const Instance& instance);

		std::string Value() const;
	};
}
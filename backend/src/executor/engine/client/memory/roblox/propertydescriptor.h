#pragma once

#include "descriptor.h"

namespace Executor::Roblox {
	class PropertyDescriptor : public Descriptor {
	public:
		using Descriptor::Descriptor;

		bool IsScriptable() const;
		void SetScriptable(bool scriptable) const;
	};
}
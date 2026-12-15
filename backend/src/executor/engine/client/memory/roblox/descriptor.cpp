#include "descriptor.h"
#include "client/memory/offsets.h"

namespace Executor::Roblox {
	std::string Descriptor::Name() const {
		uintptr_t name_ptr = ReadFrom<uintptr_t>(Offsets::Descriptor::Name);

		std::string name = "";

		try {
			name = process->Read<std::string>(name_ptr);
		}
		catch (...) {}

		return name;
	}
}
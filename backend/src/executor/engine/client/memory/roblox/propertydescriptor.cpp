#include "propertydescriptor.h"

#include "client/memory/offsets.h"

namespace Executor::Roblox {
	bool PropertyDescriptor::IsScriptable() const {
		return (ReadFrom<uint32_t>(Offsets::PropertyDescriptor::Flags) & Offsets::PropertyDescriptor::ScriptableMask) != 0;
	}

	void PropertyDescriptor::SetScriptable(bool scriptable) const {
        uint32_t flags = ReadFrom<uint32_t>(Offsets::PropertyDescriptor::Flags);

        if (scriptable) {
            flags |= Offsets::PropertyDescriptor::ScriptableMask;
        }
        else {
            flags &= ~Offsets::PropertyDescriptor::ScriptableMask;
        }

        WriteTo<uint32_t>(Offsets::PropertyDescriptor::Flags, flags);
	}
}
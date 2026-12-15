#include "extraspace.h"
#include "client/memory/offsets.h"

namespace Executor::Luau {
	uintptr_t ExtraSpace::IdentityToCapabilities(int identity) {
        uintptr_t result;

        switch (identity) {
            case 1:
            case 4:
            result = 0x2000000000000003LL;
            break;
            case 3:
            result = 0x300000000000000BLL;
            break;
            case 5:
            result = 0x2000000000000001LL;
            break;
            case 6:
            result = 0x700000000000000BLL;
            break;
            case 7:
            case 8:
            result = 0x200000000000003FLL;
            break;
            case 9:
            case 0xD:
            result = 12;
            break;
            case 0xA:
            result = 0x6000000000000003LL;
            break;
            case 0xB:
            result = 0x2000000000000000LL;
            break;
            case 0xC:
            result = 0x1000000000000000LL;
            break;
            default:
            result = 0;
            break;
        }

        return 0x3FFFFFFFFFFF00LL | result;
    }

	void ExtraSpace::SetIdentity(int identity) {
		WriteTo<int>(Offsets::ExtraSpace::Identity, identity);
	}

	int ExtraSpace::GetIdentity() {
		return ReadFrom<int>(Offsets::ExtraSpace::Identity);
	}

	void ExtraSpace::SetCapabilities(uintptr_t capabilities) {
		WriteTo<uintptr_t>(Offsets::ExtraSpace::Capabilities, capabilities);
	}

	uintptr_t ExtraSpace::GetCapabilities() {
		return ReadFrom<uintptr_t>(Offsets::ExtraSpace::Capabilities);
	}

	Roblox::LuaSourceContainer ExtraSpace::Source() const {
		return Roblox::LuaSourceContainer(ReadFrom<uintptr_t>(Offsets::ExtraSpace::Source), process);
	}
}
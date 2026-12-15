#include "scriptcontext.h"

#include "modulescript.h"

#include "services/logger.h"

#include "client/memory/offsets.h"
#include "client/memory/encryptions.h"

#include "client/memory/luau/luastate.h"


namespace Executor::Roblox {
	ScriptContext::ScriptContext(const Instance& instance)
		: Instance(instance) {
	}

	bool ScriptContext::GetRequireBypass() const {
		return ReadFrom<uint8_t>(Offsets::ScriptContext::RequireBypass) != 0;
	}

	void ScriptContext::SetRequireBypass(bool state) const {
		WriteTo<uint8_t>(Offsets::ScriptContext::RequireBypass, state ? 1 : 0);
	}

	Luau::LuaState ScriptContext::LuaState(ScriptContext::Context context) const {
		uintptr_t asraw = Offsets::ScriptContext::GlobalStates + Offsets::ScriptContext::VMStateSize * context + Offsets::ScriptContext::VMStateToState + Offsets::ScriptContext::StateToAsRaw;

		uint32_t low = ReadEncryptedFrom<uint32_t>(asraw, Encryptions::ScriptContext::VMSTATE_ENC);
		uint32_t high = ReadEncryptedFrom<uint32_t>(asraw + 0x4, Encryptions::ScriptContext::VMSTATE_ENC, asraw);

		uintptr_t luastate = (static_cast<uintptr_t>(high) << 32) | low;

		return Luau::LuaState(luastate, process);
	}

    std::vector<ModuleScript> ScriptContext::LoadedModules(const Logger& logger) const {
        std::vector<ModuleScript> loaded_modules;

        uintptr_t set = address + Offsets::ScriptContext::Facet + Offsets::ScriptContext::LoadedModules;

        int size = process->Read<int>(set + 0x8);

        if (size == 0)
            return loaded_modules;

        uintptr_t head = process->Read<uintptr_t>(set);
        uintptr_t root = process->Read<uintptr_t>(head + 0x8);
        
        std::vector<uintptr_t> stack;
        uintptr_t node = root;

        while (node != head || !stack.empty()) {
            while (node != head) {
                stack.push_back(node);
                node = process->Read<uintptr_t>(node);
            }

            node = stack.back();
            stack.pop_back();

            uintptr_t module = process->Read<uintptr_t>(node + 0x20);

            if (module) {
                loaded_modules.emplace_back(module, process);
            }

            node = process->Read<uintptr_t>(node + 0x10);
        }

        return loaded_modules;
    }
}
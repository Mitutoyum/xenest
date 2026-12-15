#pragma once

#include <vector>
#include "instance.h"


namespace Executor {
	class Logger;
}

namespace Executor::Luau {
	class LuaState;
}

namespace Executor::Roblox {
	class ModuleScript;

	class ScriptContext : public Instance {
	public:
		enum Context {
			UserScript = 0,
			CoreScript = 1
		};
	public:
		using Instance::Instance;
		ScriptContext(const Instance& instance);

		bool GetRequireBypass() const;
		void SetRequireBypass(bool state) const;

		Luau::LuaState LuaState(Context context) const;
		std::vector<ModuleScript> LoadedModules(const Logger& logger) const;
	};
}
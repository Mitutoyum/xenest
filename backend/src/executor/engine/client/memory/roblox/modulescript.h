#pragma once

#include <cstdint>
#include <optional>

#include "luasourcecontainer.h"

namespace Executor::Luau {
	class LuaState;
}

namespace Executor::Roblox {
	class ModuleScript : public LuaSourceContainer {
	private:
		std::optional<std::pair<uintptr_t, uint64_t>> old_bytecode;
	public:
		using LuaSourceContainer::LuaSourceContainer;

		std::string GetBytecode() const;
		void SetBytecode(const std::string& bytecode);
		void RevertBytecode();

		void SetReloadRequested(bool state) const;
		bool GetReloadRequested() const;

		void SpoofWith(uintptr_t instance) const;
		Luau::LuaState Thread() const;
	};
}
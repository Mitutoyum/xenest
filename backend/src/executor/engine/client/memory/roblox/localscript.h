#pragma once

#include <optional>

#include "luasourcecontainer.h"

namespace Executor::Luau {
	class LuaState;
}

namespace Executor::Roblox {
	class LocalScript : public LuaSourceContainer {
	private:
		std::optional<std::pair<uintptr_t, uint64_t>> old_bytecode;
	public:
		using LuaSourceContainer::LuaSourceContainer;

		std::string GetBytecode() const;
		void SetBytecode(const std::string& bytecode);
		void RevertBytecode();

		Luau::LuaState Thread() const;
	};
}
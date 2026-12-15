#pragma once

#include "client/bridge/listeners/listener.h"

namespace Executor {
	class Bridge;
	class Process;
	class HookRegistry;
}

namespace Executor::Listeners {
	class RestoreFunction : public Listener {
	private:
		Bridge& bridge;
		const Process& process;
		HookRegistry& hook_registry;
	public:
		RestoreFunction(Bridge& bridge, const Process& process, HookRegistry& hook_registry);
		std::string GetAction() const override;
		void Callback(const Message& data) override;
	};
}
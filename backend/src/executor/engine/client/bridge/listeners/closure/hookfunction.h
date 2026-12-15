#pragma once

#include "client/bridge/listeners/listener.h"

namespace Executor {
	class Bridge;
	class Process;
	class HookRegistry;
	class Logger;
}

namespace Executor::Listeners {
	class HookFunction : public Listener {
	private:
		Bridge& bridge;
		const Process& process;
		HookRegistry& hook_registry;
		const Logger& logger;
	public:
		HookFunction(Bridge& bridge, const Process& process, HookRegistry& hook_registry, const Logger& logger);
		std::string GetAction() const override;
		void Callback(const Message& data) override;
	};
}
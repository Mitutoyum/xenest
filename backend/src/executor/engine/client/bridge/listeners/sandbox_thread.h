#pragma once

#include "client/bridge/listeners/listener.h"

namespace Executor {
	class Bridge;
	class Process;
	class Logger;
}

namespace Executor::Listeners {
	class SandboxThread : public Listener {
	private:
		Bridge& bridge;
		const Process& process;
		const Logger& logger;
	public:
		SandboxThread(Bridge& bridge, const Process& process, const Logger& logger);
		std::string GetAction() const override;
		void Callback(const Message& data) override;
	};
}
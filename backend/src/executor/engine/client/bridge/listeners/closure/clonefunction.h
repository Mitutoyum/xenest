#pragma once

#include "client/bridge/listeners/listener.h"

namespace Executor {
	class Bridge;
	class Process;
}

namespace Executor::Listeners {
	class CloneFunction : public Listener {
	private:
		Bridge& bridge;
		const Process& process;
	public:
		CloneFunction(Bridge& bridge, const Process& process);
		std::string GetAction() const override;
		void Callback(const Message& data) override;
	};
}
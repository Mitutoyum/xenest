#pragma once

#include "client/bridge/listeners/listener.h"

namespace Executor {
	class Bridge;
	class Process;
	class Container;
	class Logger;
}

namespace Executor::Listeners {
	class FilterGC : public Listener {
	private:
		Bridge& bridge;
		const Process& process;
		const Container& container;
		const Logger& logger;
	public:
		FilterGC(Bridge& bridge, const Process& process, const Container& container, const Logger& logger);
		std::string GetAction() const override;
		void Callback(const Message& data) override;
	};
}
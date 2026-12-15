#pragma once

#include "client/bridge/listeners/listener.h"

namespace Executor {
	class Bridge;
	class Process;
	class Container;
}

namespace Executor::Listeners {
	class CheckCaller : public Listener {
	private:
		Bridge& bridge;
		const Process& process;
		const Container& container;
	public:
		CheckCaller(Bridge& bridge, const Process& process, const Container& container);
		std::string GetAction() const override;
		void Callback(const Message& data) override;
	};
}
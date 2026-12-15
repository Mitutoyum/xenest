#pragma once

#include "client/bridge/listeners/listener.h"

namespace Executor {
	class Bridge;
	class Process;
}

namespace Executor::Listeners {
	class GetScriptClosure : public Listener {
	private:
		Bridge& bridge;
		const Process& process;
	public:
		GetScriptClosure(Bridge& bridge, const Process& process);
		std::string GetAction() const override;
		void Callback(const Message& data) override;
	};
}
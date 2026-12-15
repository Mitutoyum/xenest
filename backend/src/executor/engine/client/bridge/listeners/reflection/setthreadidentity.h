#pragma once

#include "client/bridge/listeners/listener.h"
namespace Executor {
	class Bridge;
	class Process;
}
namespace Executor::Listeners {
	class SetThreadIdentity : public Listener {
	private:
		Bridge& bridge;
		const Process& process;
	public:
		SetThreadIdentity(Bridge& bridge, const Process& process);
		std::string GetAction() const override;
		void Callback(const Message& data) override;
	};
}
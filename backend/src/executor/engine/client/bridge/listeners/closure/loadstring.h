#pragma once

#include "client/bridge/listeners/listener.h"

namespace Executor {
	class Bridge;
	class Process;
	class Bytecoder;
	class Logger;	
}

namespace Executor::Listeners {
	class Loadstring : public Listener {
	private:
		Bridge& bridge;
		const Process& process;
		Bytecoder& bytecoder;
		const Logger& logger;
	public:
		Loadstring(Bridge& bridge, const Process& process, Bytecoder& bytecoder, const Logger& logger);

		std::string GetAction() const override;
		void Callback(const Message& data) override;
	};
}
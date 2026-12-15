#pragma once

#include "client/bridge/listeners/listener.h"

#include <bytecoder/bytecoder.h>

namespace Executor {
	class Bridge;
	class Process;
	class Bytecode;
	class Logger;
}

namespace Executor::Listeners {
	class GetScriptBytecode : public Listener {
	private:
		Bridge& bridge;
		const Process& process;
		Bytecoder& bytecoder;
		const Logger& logger;

	public:
		GetScriptBytecode(Bridge& bridge, const Process& process, Bytecoder& bytecoder, const Logger& logger);
		std::string GetAction() const override;
		void Callback(const Message& data) override;
	};
}
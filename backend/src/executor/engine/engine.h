#pragma once

#include <string>
#include <cstdint>
#include <expected>
#include <bytecoder/bytecoder.h>

#include "services/paths.h"
#include "services/logger.h"
#include "services/settings.h"
#include "services/client_manager.h"

namespace Executor {
	class Engine {
	private:
		Paths paths;
		Logger logger;
		Settings settings;
		Bytecoder bytecoder;
		ClientManager client_manager;
	public:
		Engine();
		
		void SetLogCallback(LogCallback callback);
		void SetAutoExecute(bool toggle);
		void SetAutoInject(bool toggle);

		std::expected<void, std::string> Attach(uint32_t PID);
		std::expected<void, std::string> AttachAll();

		std::expected<void, std::string> Execute(uint32_t PID, const std::string& source);
		std::expected<void, std::string> ExecuteAll(const std::string& source);
	};
};
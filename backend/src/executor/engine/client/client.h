#pragma once

#include <string>
#include <cstdint>
#include <expected>
#include <bytecoder/bytecoder.h>

#include "process.h"
#include "container.h"
#include "bridge/bridge.h"
#include "hook_registry.h"
#include "teleport_queue.h"
#include "teleport_handler.h"

#include "services/paths.h"
#include "services/settings.h"
#include "services/logger.h"

namespace Executor {
	class Client {
	private:
		Bytecoder& bytecoder;
		const Paths& paths;
		const Settings& settings;
		const Logger& logger;

		Process process;
		Container container;
		HookRegistry hook_registry;
		TeleportQueue teleport_queue;
		TeleportHandler teleport_handler;
		Bridge bridge;

		std::jthread thread;
		std::atomic<bool> is_attached = false;
		std::atomic<bool> is_established = false;
	private:
		std::expected<void, std::string> OnAttach();
		std::expected<void, std::string> OnTeleport();
		std::expected<void, std::string> OnAutoExecute();
	public:
		Client(
			uint32_t PID,
			Bytecoder& bytecoder,
			const Paths& paths,
			const Settings& settings,
			const Logger& logger
		);
		~Client();

		void Attach();
		void Detach();

		bool IsAttached() const;
		bool IsEstablished() const;
		uint32_t GetProcessId() const;

		std::expected<void, std::string> Execute(const std::string& source);
		std::expected<void, std::string> Execute(const std::vector<std::string>& sources);

		std::expected<void, std::string> ExecuteBytecode(const std::string& bytecode);
		std::expected<void, std::string> ExecuteBytecode(const std::vector<std::string>& bytecodes);
	};
}
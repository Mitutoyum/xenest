#include "engine.h"

#include "client/client.h"
#include "shared/process.h"

#include <string>
#include <vector>
#include <expected>

namespace Executor {
	Engine::Engine() : client_manager(bytecoder, paths, settings, logger) {

	}

	void Engine::SetLogCallback(LogCallback callback) {
		logger.SetCallback(std::move(callback));
	}

	void Engine::SetAutoExecute(bool toggle) {
		settings.auto_execute = toggle;
	}

	void Engine::SetAutoInject(bool toggle) {
		settings.auto_inject = toggle;
	}

	std::expected<void, std::string> Engine::Attach(uint32_t PID) {
		return client_manager.CreateClient(PID);
	}

	std::expected<void, std::string> Engine::AttachAll() {
		std::vector<uint32_t> PIDs = Shared::Process::FindProcessIds(L"RobloxPlayerBeta.exe");

		if (PIDs.empty()) {
			return std::unexpected("No Roblox process found");
		}

		for (const auto& PID : PIDs) {
			if (auto client = client_manager.GetClient(PID); client) {
				continue;
			}

			if (auto result = Attach(PID); !result) {
				return result;
			}
		}

		return {};
	}

	std::expected<void, std::string> Engine::Execute(uint32_t PID, const std::string& script) {
		auto client = client_manager.GetClient(PID);

		if (!client) {
			return std::unexpected("Process " + std::to_string(PID) + " is not injected");
		}

		auto result = client->Execute(script);

		if (!result)
			logger.Info(result.error());

		return result;
	}

	std::expected<void, std::string> Engine::ExecuteAll(const std::string& source) {
		for (auto client : client_manager.GetClients()) {
			if (auto result = client->Execute(source); !result) {
				return result;
			}
		}

		return {};
	}
}
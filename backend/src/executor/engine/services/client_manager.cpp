#include "client_manager.h"

#include "executor/engine/client/client.h"

#include "paths.h"
#include "logger.h"
#include "settings.h"

#include <shared/process.h>

namespace Executor {
	ClientManager::ClientManager(
		Bytecoder& bytecoder,
		const Paths& paths,
		const Settings& settings,
		const Logger& logger
	) : bytecoder(bytecoder), paths(paths), settings(settings), logger(logger) {
		monitor_thread = std::jthread([&](std::stop_token st) {
			while (!st.stop_requested()) {
				std::vector<uint32_t> inactive_PIDs;

				{
					std::lock_guard lock(mutex);
					for (const auto& [PID, client] : clients) {
						if (!client->IsAttached()) {
							inactive_PIDs.push_back(PID);
						}
					}
				}

				for (uint32_t PID : inactive_PIDs) {
					RemoveClient(PID);
				}

				std::this_thread::sleep_for(std::chrono::milliseconds(100));
			}	
		});

		autoinject_thread = std::jthread([&](std::stop_token st) {
			while (!st.stop_requested()) {
				if (settings.auto_inject) {
					auto PIDs = Shared::Process::FindProcessIds(L"RobloxPlayerBeta.exe");

					for (const auto& PID : PIDs) {
						if (st.stop_requested())
							break;

						if (GetClient(PID))
							continue;

						if (auto result = CreateClient(PID); !result) {
							logger.Info(result.error());
						}
					}
				}

				std::this_thread::sleep_for(std::chrono::seconds(1));
			}
		});
	}

	ClientManager::~ClientManager() {
		monitor_thread.request_stop();
		autoinject_thread.request_stop();

		monitor_thread.join();
		autoinject_thread.join();
	}

	std::expected<void, std::string> ClientManager::CreateClient(uint32_t PID) {
		if (!Shared::Process::IsProcessNamed(PID, L"RobloxPlayerBeta.exe"))
			return std::unexpected("Process is not Roblox");

		std::lock_guard lock(mutex);

		if (clients.contains(PID))
			return std::unexpected("Process " + std::to_string(PID) + " is already attached");

		try {
			auto client = std::make_unique<Client>(
				PID,
				bytecoder,
				paths,
				settings,
				logger
			);

			client->Attach();

			clients.emplace(PID, std::move(client));
		} catch (const std::exception& e) {
			return std::unexpected(e.what());
		}
		catch (...) {
			return std::unexpected("Unknown exception occurred");
		}

		return {};
	}

	void ClientManager::RemoveClient(uint32_t PID) {
		std::lock_guard lock(mutex);
		clients.erase(PID);
	}

	void ClientManager::RemoveClients() {
		std::lock_guard<std::mutex> lock(mutex);
		clients.clear();
	}

	Client* ClientManager::GetClient(uint32_t PID) const {
		std::lock_guard lock(mutex);

		auto it = clients.find(PID);

		if (it != clients.end()) {
			auto& client = it->second;

			if (!client->IsAttached()) {
				return nullptr;
			}

			return client.get();
		}

		return nullptr;
	}

	std::vector<Client*> ClientManager::GetClients() const {
		std::lock_guard lock(mutex);

		std::vector<Client*> clients;
		clients.reserve(this->clients.size());

		for (auto& [PID, client] : this->clients) {
			clients.push_back(client.get());
		}

		return clients;
	}
}
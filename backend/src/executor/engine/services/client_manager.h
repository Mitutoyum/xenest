#pragma once

#include <mutex>
#include <thread>
#include <memory>
#include <vector>
#include <string>
#include <expected>
#include <unordered_map>

namespace Executor {
    class Client;
    class Bytecoder;

    class Paths;
    class Logger;
    class Settings;

    class ClientManager {
    private:
        Bytecoder& bytecoder;
		const Paths& paths;
		const Settings& settings;
        const Logger& logger;
        
        std::unordered_map<uint32_t, std::unique_ptr<Client>> clients;
        mutable std::mutex mutex;

        std::jthread monitor_thread;
        std::jthread autoinject_thread;

        
    public:
        ClientManager(Bytecoder& bytecoder, const Paths& paths, const Settings& settings, const Logger& logger);
        ~ClientManager();

        std::expected<void, std::string> CreateClient(uint32_t PID);

        void RemoveClient(uint32_t PID);
        void RemoveClients();

        Client* GetClient(uint32_t PID) const;
        std::vector<Client*> GetClients() const;
    };
}
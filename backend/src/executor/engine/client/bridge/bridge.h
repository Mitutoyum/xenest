#pragma once

#include <map>
#include <mutex>
#include <queue>
#include <memory>
#include <future>
#include <concepts>
#include <expected>
#include <unordered_map>

#include "message.h"
#include "session.h"
#include "thread_pool.h"

namespace Executor {
	using DynamicListenerCallback = std::function<void(const Message&)>;

	namespace Listeners {
		class Listener;
		class DynamicListener;
	}

	class Stream;
	class Process;
	class Bytecoder;
	class Container;
    class Paths;
	class HookRegistry;
    class TeleportQueue;
	class Logger;

	class Bridge {
	public:
		static constexpr int window_size = 16;
	private:
		const Process& process;

		const Paths& paths;
		Bytecoder& bytecoder;
		const Container& container;
		HookRegistry& hook_registry;
		TeleportQueue& teleport_queue;

		const Logger& logger;

		std::atomic<bool> is_running{ false };
		std::atomic<std::shared_ptr<Session>> session{ nullptr };

		std::vector<std::unique_ptr<Listeners::Listener>> listeners;
		mutable std::mutex listener_mutex;

		std::unordered_map<std::string, std::unique_ptr<std::promise<Message>>> requests;
		mutable std::mutex request_mutex;

		std::unordered_map<std::string, std::shared_ptr<Stream>> streams;
		mutable std::mutex stream_mutex;

		std::queue<std::string> send_queue;
		mutable std::mutex send_mutex;

		std::queue<std::string> receive_queue;
		mutable std::mutex receive_mutex;

		ThreadPool thread_pool;
		std::thread send_thread;
		std::thread receive_thread;
		std::thread dispatch_thread;
	private:
		void SendThread();
		void ReceiveThread();
		void DispatchThread();
		void OnMessageReceived(std::string buffer) const;
	public:
		Bridge(
			const Process& process,
			const Paths& paths,
			Bytecoder& bytecoder,
			const Container& container,
			HookRegistry& hook_registry,
			TeleportQueue& teleport_queue,

			const Logger& logger
		);
		~Bridge();

		void Start();
		void Stop();

		std::expected<void, std::string> AttachSession(uintptr_t session_address);
		void DetachSession();

		template <typename T, typename... Args> requires std::derived_from<T, Listeners::Listener>
        void RegisterListener(Args&&... args) {
            auto listener = std::make_unique<T>(
                std::forward<Args>(args)...
            );

			std::lock_guard lock(listener_mutex);
			listeners.push_back(std::move(listener));
        }

		void RegisterListener(const std::string& action, DynamicListenerCallback callback);
		void UnregisterListener(const std::string& action);

		std::shared_ptr<Stream> CreateStream(std::optional<std::string> id = std::nullopt);
		void CloseStream(const std::string& id);

		void Send(std::string message);
		void Send(const Message& message);
		std::optional<Message> SendAndReceive(Message& message, std::chrono::steady_clock::duration timeout = std::chrono::seconds(5));

	};
}
#pragma once

#include <map>
#include <mutex>
#include <queue>
#include <chrono>
#include <string>
#include <expected>
#include <condition_variable>

#include <msgpack.hpp>

#include "message.h"

namespace Executor {
	class Bridge;
	class Logger;

	class Stream {
	private:
		std::string id;
		Bridge& bridge;
		const Logger& logger;

		std::queue<Message> queue;
		std::condition_variable cv;
		std::mutex mutex;

		bool is_closed{ false };
	public:
		Stream(std::string id, Bridge& bridge, const Logger& logger);

		void Send(Message& message);
		std::expected<Message, std::string> Receive(std::chrono::steady_clock::duration timeout = std::chrono::seconds(5));

		void Notify();
		bool Wait(std::chrono::steady_clock::duration timeout = std::chrono::seconds(5));

		void Push(Message message);
		void Close();

		bool IsClosed();
		const std::string& Id() const;
	};
}
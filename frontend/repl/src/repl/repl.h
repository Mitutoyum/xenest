#pragma once

#include <string>
#include <memory>
#include <vector>
#include <thread>
#include <unordered_map>
#include <linenoise.hpp>
#include <mutex>
#include <queue>

#include "context.h"

namespace Executor {
	namespace Commands {
		class Command;
	}
	
	class REPL {
	private:
		Context context;

		std::mutex print_mutex;
		bool editing = false;

		std::vector<std::unique_ptr<Commands::Command>> commands;
		std::unordered_map<std::string, Commands::Command*> command_lookup;
	private:
		void RegisterCommand(std::unique_ptr<Commands::Command> command);
	public:
		REPL();
		~REPL();

		void Run();
		void Stop();

		void Print(const std::string& message);
	};
}
#include "repl.h"

#include "executor/executor.h"

#include "commands/command.h"
#include "commands/exit.h"
#include "commands/select.h"
#include "commands/attach.h"
#include "commands/execute.h"
#include "commands/set-autoinject.h"
#include "commands/set-autoexecute.h"

#include <iostream>
#include <string>
#include <memory>
#include <chrono>

namespace Executor {
	REPL::REPL() : context({ true, {}, [this](const std::string& message) {
			Print(message);
		}}) {
		Executor_Create();
		Executor_SetLogCallback(
			[](ExecutorLogLevel level, const char* message, void* userdata) {
				auto* repl = static_cast<REPL*>(userdata);
				repl->Print(message);
			},
			this
		);

		RegisterCommand(std::make_unique<Commands::Exit>());
		RegisterCommand(std::make_unique<Commands::Select>());
		RegisterCommand(std::make_unique<Commands::Execute>());
		RegisterCommand(std::make_unique<Commands::Attach>());
		RegisterCommand(std::make_unique<Commands::SetAutoInject>());
		RegisterCommand(std::make_unique<Commands::SetAutoExecute>());
	}

	REPL::~REPL() {
		Stop();
		Executor_Destroy();
	}

	void REPL::RegisterCommand(std::unique_ptr<Commands::Command> command) {
		Commands::Command* ptr = command.get();

		std::vector<std::string> names = command->Alias();
		names.push_back(command->Name());

		for (const auto& name : names) {
			if (command_lookup.contains(name)) {
				continue;
			}

			command_lookup[name] = ptr;
		}

		commands.push_back(std::move(command));
	}

	void REPL::Run() {
		context.running = true;

		while (context.running) {
			std::string input;

			{ 
				std::lock_guard lock(print_mutex);
				editing = true;
			}

			bool quit = linenoise::Readline("> ", input);

			{
				std::lock_guard lock(print_mutex);
				editing = false;
			}

			if (quit) break;
			if (input.empty()) continue;

			std::vector<std::string> args;
			std::stringstream stream(input);
			std::string arg;
			while (stream >> arg) args.push_back(arg);

			if (args.empty()) continue;

			auto it = command_lookup.find(args[0]);

			if (it == command_lookup.end()) {
				std::cout << "Unknown command\n";
				continue;
			}

			args.erase(args.begin());

			try {

			it->second->Callback(args, context);
			} catch (const std::exception& e) {
				std::cout << e.what() << std::endl;
			}
		}

		context.running = false;
	}

	void REPL::Stop() {
		context.running = false;
	}

	void REPL::Print(const std::string& message) {
		std::lock_guard lock(print_mutex);

		if (editing) {
			linenoise::HideLine();
			std::cout << message << std::flush;
			linenoise::ShowLine();
		} else {
			std::cout << message << std::flush;
		}
	}
}
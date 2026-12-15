#include "execute.h"

#include <executor/executor.h>

#include <fstream>
#include <sstream>
#include <iostream>

namespace Executor::Commands {
	std::string Execute::Name() const {
		return "execute";
	}

	std::string Execute::Usage() const {
		return "execute [PID]";
	}

	std::string Execute::Description() const {
		return "Executes the selected file, no PID provided = all clients";
	}

	std::vector<std::string> Execute::Alias() const {
		return {};
	}

	void Execute::Callback(const std::vector<std::string>& args, Context& context) {
		if (context.script_path.empty()) {
			context.print("No file was selected\n");
			return;
		}

		std::ifstream file(context.script_path);

		if (!file.is_open()) {
			context.print("Failed to open file\n");
			return;
		};


		std::stringstream buffer;
		buffer << file.rdbuf();

		if (args.empty()) {
			auto result = Executor_ExecuteAll(buffer.str().c_str());


			if (!result) {
				char error_message[256];

				int32_t length = Executor_GetLastErrorMessage(
					error_message,
					sizeof(error_message)
				);

				context.print(std::string(error_message) + "\n");
			}
		}
		else {
			uint32_t PID = static_cast<uint32_t>(std::stoul(args.front(), nullptr, 10));

			auto result = Executor_Execute(PID, buffer.str().c_str());

			if (!result) {
				char error_message[256];

				int32_t length = Executor_GetLastErrorMessage(
					error_message,
					sizeof(error_message)
				);

				context.print(std::string(error_message) + "\n");
			}
		}
	}
}
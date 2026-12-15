#include "attach.h"

#include <string>
#include <memory>
#include <Windows.h>

#include <executor/executor.h>

namespace Executor::Commands {
	std::string Attach::Name() const {
		return "attach";
	}

	std::string Attach::Usage() const {
		return "attach [PID]";
	}

	std::string Attach::Description() const {
		return "Attaches to Roblox";
	}

	std::vector<std::string> Attach::Alias() const {
		return { "inject" };
	}

	void Attach::Callback(const std::vector<std::string>& args, Context& context) {
		if (args.empty()) {
			auto result = Executor_AttachAll();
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

			auto result = Executor_Attach(PID);

			if (!result) {
				char error_message[256];

				int length = Executor_GetLastErrorMessage(
					error_message,
					sizeof(error_message)
				);

				context.print(std::string(error_message) + "\n");
			}
		}
	}
}
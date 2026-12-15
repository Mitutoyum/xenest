#include "set-autoexecute.h"

#include <executor/executor.h>

#include <fstream>
#include <sstream>
#include <iostream>

namespace Executor::Commands {
	std::string SetAutoExecute::Name() const {
		return "set-autoexecute";
	}

	std::string SetAutoExecute::Usage() const {
		return "set-autoexecute <on/off>";
	}

	std::string SetAutoExecute::Description() const {
		return "Set Auto Execute";
	}

	std::vector<std::string> SetAutoExecute::Alias() const {
		return {};
	}

	void SetAutoExecute::Callback(const std::vector<std::string>& args, Context& context) {
        if (args.empty()) {
			context.print("Usage: set-autoexecute <on/off>\n");
            return;
		}

        std::string toggle = args[0];

        if (toggle != "on" && toggle != "off") {
            context.print("Usage: set-autoexecute <on/off>\n");
            return;
        }

        bool enabled = args[0] == "on";

        Executor_SetAutoExecute(enabled);
	}
}
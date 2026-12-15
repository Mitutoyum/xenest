#include "set-autoinject.h"

#include <executor/executor.h>

#include <fstream>
#include <sstream>
#include <iostream>

namespace Executor::Commands {
	std::string SetAutoInject::Name() const {
		return "set-autoinject";
	}

	std::string SetAutoInject::Usage() const {
		return "set-autoinject <on/off>";
	}

	std::string SetAutoInject::Description() const {
		return "Set Auto Inject";
	}

	std::vector<std::string> SetAutoInject::Alias() const {
		return {};
	}

	void SetAutoInject::Callback(const std::vector<std::string>& args, Context& context) {
        if (args.empty()) {
			context.print("Usage: set-autoinject <on/off>\n");
            return;
		}

        std::string toggle = args[0];

        if (toggle != "on" && toggle != "off") {
            context.print("Usage: set-autoinject <on/off>\n");
            return;
        }

        bool enabled = args[0] == "on";

        Executor_SetAutoInject(enabled);
	}
}
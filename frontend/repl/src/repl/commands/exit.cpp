#include "exit.h"
#include "repl/repl.h"

namespace Executor::Commands {
	std::string Exit::Name() const {
		return "exit";
	}

	std::string Exit::Usage() const {
		return "exit";
	}

	std::string Exit::Description() const {
		return "Exit the program";
	}

	std::vector<std::string> Exit::Alias() const {
		return { "quit" };
	}

	void Exit::Callback(const std::vector<std::string>& args, Context& context) {
		context.running = false;
	}
}
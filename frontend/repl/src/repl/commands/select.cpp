#include "select.h"

#include <filesystem>
#include <iostream>

namespace Executor::Commands {
	std::string Select::Name() const {
		return "select";
	}

	std::string Select::Usage() const {
		return "select <file>";
	}

	std::string Select::Description() const {
		return "Selects file for execution";
	}

	std::vector<std::string> Select::Alias() const {
		return {};
	}

	void Select::Callback(const std::vector<std::string>& args, Context& context) {
		if (args.empty()) {
			context.print("Usage: select <path>\n");
            return;
		}
		
		std::string path = args[0];
		std::filesystem::path fs_path(path);

		if (!std::filesystem::is_regular_file(fs_path)) {
			context.print("Invalid path\n");
			return;
		}

		context.script_path = fs_path;
		context.print(fs_path.filename().string() + " has been selected\n");
	}
}
#include "paths.h"

namespace Executor {
    Paths::Paths() {
        root = std::filesystem::current_path();
		workspace = root / "workspace";
		autoexec = root / "autoexec";

		std::filesystem::create_directories(workspace);
		std::filesystem::create_directories(autoexec);
    }
}
#pragma once

#include <string>
#include <vector>

#include "repl/context.h"

namespace Executor::Commands {
	class Command {
	public:
		virtual ~Command() = default;
		virtual std::string Name() const = 0;
		virtual std::string Usage() const = 0;
		virtual std::string Description() const = 0;
		virtual std::vector<std::string> Alias() const = 0;
		virtual void Callback(const std::vector<std::string>& args, Context& context) = 0;
	};
}
#pragma once

#include "command.h"

namespace Executor::Commands {
	class SetAutoExecute final: public Command {
	public:
		std::string Name() const override;
		std::string Usage() const override;
		std::string Description() const override;
		std::vector<std::string> Alias() const override;
		void Callback(const std::vector<std::string>& args, Context& context) override;
	};
}
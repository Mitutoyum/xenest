#include "teleport_queue.h"

namespace Executor {
    TeleportQueue::TeleportQueue(Bytecoder& bytecoder) : bytecoder(bytecoder) {

    }

    void TeleportQueue::Push(const std::string& source) {
        auto bytecode = bytecoder.Compile("return function(...)" + source + "\nend");

		auto result = std::make_shared<std::expected<std::string, std::string>>(
			std::move(bytecode)
		);

        std::lock_guard lock(mutex);

        queue.push_back(result);
    }

    std::vector<std::shared_ptr<std::expected<std::string, std::string>>> TeleportQueue::All() const {
        std::lock_guard lock(mutex);
        
        return queue;
    }
}
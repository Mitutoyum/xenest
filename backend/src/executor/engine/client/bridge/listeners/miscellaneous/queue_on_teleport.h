#pragma once

#include "client/bridge/listeners/listener.h"

namespace Executor {
	class Bridge;
	class Process;
	class TeleportQueue;
}

namespace Executor::Listeners {
	class QueueOnTeleport : public Listener {
	private:
		Bridge& bridge;
		const Process& process;
		TeleportQueue& teleport_queue;
	public:
		QueueOnTeleport(Bridge& bridge, const Process& process, TeleportQueue& teleport_queue);
		std::string GetAction() const override;
		void Callback(const Message& data) override;
	};
}
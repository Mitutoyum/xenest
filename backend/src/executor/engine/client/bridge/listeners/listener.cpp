#include "listener.h"
#include "client/bridge/bridge.h"

namespace Executor::Listeners {
	DynamicListener::DynamicListener(std::string action, DynamicListenerCallback callback) : action(std::move(action)), callback(std::move(callback)) {}

	std::string DynamicListener::GetAction() const {
		return action;
	}

	void DynamicListener::Callback(const Message& data) {
		if (callback) {
			callback(data);
		}
	}
}
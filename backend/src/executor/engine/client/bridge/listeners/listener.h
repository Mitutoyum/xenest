#pragma once

#include <string>
#include <functional>

namespace Executor {
	class Message;
	using DynamicListenerCallback = std::function<void(const Message&)>;
}

namespace Executor::Listeners {
	class Listener {
	public:
		virtual ~Listener() = default;

		virtual std::string GetAction() const = 0;
		virtual void Callback(const Message& data) = 0;
	};

	class DynamicListener : public Listener {
	private:
		std::string action;
		DynamicListenerCallback callback;
	public:
		DynamicListener(std::string action, DynamicListenerCallback callback);

		std::string GetAction() const override;
		void Callback(const Message& data) override;
	};
}
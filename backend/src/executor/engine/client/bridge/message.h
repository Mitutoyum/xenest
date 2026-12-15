#pragma once

#include <map>
#include <string>
#include <vector>
#include <cstdint>

#include <msgpack.hpp>

namespace Executor {
	using MsgPackMap = std::map<std::string, msgpack::object>;

	class Message {
	private:
		msgpack::object_handle handle;
		msgpack::zone zone;
		MsgPackMap data;
	public:
		Message() = default;
		Message(msgpack::object_handle handle);

		template <typename T>
		T Get(const std::string& key) const {
			auto it = data.find(key);

			if (it == data.end())
				throw std::runtime_error("Missing message field: " + key);

			return it->second.as<T>();
		}

		template <typename T>
		void Set(const std::string& key, const T& value) {
			data[key] = msgpack::object(value, zone);
		}

		bool Has(const std::string& key) const;
		void Clear();

		std::string Serialize() const;
		static Message Deserialize(const std::string& data);

		const MsgPackMap& GetData() const {
			return data;
		}
    };
}
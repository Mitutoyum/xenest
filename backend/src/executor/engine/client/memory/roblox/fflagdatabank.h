// #pragma once

// #include <string>
// #include <expected>
// #include <unordered_map>

// #include "executor/remote_object.h"

// namespace Executor::Roblox {
// 	class FFlagDataBank : public RemoteObject {
// 	public:
// 		class FFlag {
// 		private:
// 			const Process* _process;

// 			std::string _name;
// 			uintptr_t _address;
// 			bool _is_registered;
// 		public:
// 			FFlag(const std::string& name, uintptr_t address, bool is_registered, const Process* process);

// 			const std::string& Name() const;
// 			uintptr_t Self() const;
// 			bool IsRegistered() const;

// 			template <typename T>
// 			std::expected<T, std::string> Get() const {
// 				if (!_is_registered)
// 					return std::unexpected(_name + " fflag is unregistered");

// 				T value = _process->Read<T>(_address);

// 				return value;
// 			}

// 			template <typename T>
// 			std::expected<void, std::string> Set(T value) const {
// 				if (!_is_registered)
// 					return std::unexpected(_name + " fflag is unregistered");

// 				if (!_process->Write<T>(_address, value))
// 					return std::unexpected(_name + " fflag write failed");

// 				return {};
// 			}
// 		};
// 	private:
// 		std::unordered_map<std::string, FFlag> _cached_fflags;
// 		bool _is_cached = false;
// 	public:
// 		using RemoteObject::RemoteObject;

// 		void Initialize();
// 		std::expected<FFlag, std::string> GetFFlag(const std::string_view name) const;
// 		const std::unordered_map<std::string, FFlag>& GetAllFFlags() const;
// 	};
// }


#pragma once

#include <string_view>
#include <optional>

#include "client/memory/remote_object.h"

namespace Executor::Roblox {
    class ValueGetSet;

    class FFlagDataBank : public RemoteObject {
    public:
        using RemoteObject::RemoteObject;

        static FFlagDataBank Get(const Process& process);

        ValueGetSet FindFFlag(std::string_view name) const;
    };
}
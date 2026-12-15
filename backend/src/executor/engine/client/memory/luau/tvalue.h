#pragma once

#include "client/memory/offsets.h"
#include "client/memory/remote_object.h"

namespace Executor::Luau {
	struct Extra {
		int z, y;
	};
	
	class TValue : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		int GetTypeTag() const;
		void SetTypeTag(int tt) const;

		Extra GetExtra() const;

		template <typename T>
		void SetValue(T value) const {
			WriteTo<T>(Offsets::TValue::Value, value);
		}

		template <typename T>
		T GetValue() const {
			return ReadFrom<T>(Offsets::TValue::Value);
		}

		TValue operator[](int index) {
			return TValue(address + index * 16, process);
		}
	};
}
#pragma once

#include "client/memory/offsets.h"
#include "client/memory/remote_object.h"


namespace Executor::Luau {
	class TKey : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		unsigned GetTypeTag() const;
		void SetTypeTag(unsigned tt) const;

		template <typename T>
		void SetValue(T value) const {
			WriteTo<T>(Offsets::TKey::Value, value);
		}

		template <typename T>
		T GetValue() const {
			return ReadFrom<T>(Offsets::TKey::Value);
		}
	};
}
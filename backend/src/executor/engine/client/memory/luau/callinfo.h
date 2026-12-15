#pragma once

#include "client/memory/remote_object.h"

namespace Executor::Luau {
	class TValue;

	class CallInfo : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		TValue Func() const;
		TValue Base() const;
		TValue Top() const;

		CallInfo operator[](int index) {
			return CallInfo(address + index * 48, process);
		}
	};
}
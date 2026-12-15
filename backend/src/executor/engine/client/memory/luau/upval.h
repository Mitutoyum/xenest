#pragma once

#include "client/memory/remote_object.h"

namespace Executor::Luau {
	class TValue;

	class UpVal : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		TValue V() const;
	};
}
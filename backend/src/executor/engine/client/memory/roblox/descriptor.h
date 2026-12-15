#pragma once

#include "client/memory/remote_object.h"

namespace Executor::Roblox {
	class Descriptor : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		std::string Name() const;
	};
}
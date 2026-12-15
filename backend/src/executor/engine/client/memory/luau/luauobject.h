#pragma once

#include "client/memory/remote_object.h"

namespace Executor::Luau {
    class LuauClass;
    
	class LuauObject : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

        LuauClass GetLClass() const;
	};
}
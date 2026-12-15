#pragma once

#include "client/memory/remote_object.h"
#include "client/memory/roblox/luasourcecontainer.h"

namespace Executor::Luau {
	class ExtraSpace : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;


		static uintptr_t IdentityToCapabilities(int identity);

		void SetIdentity(int identity);
		int GetIdentity();

		void SetCapabilities(uintptr_t capabilities);
		uintptr_t GetCapabilities();

		Roblox::LuaSourceContainer Source() const;
	};
}
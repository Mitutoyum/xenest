#pragma once

#include "client/memory/remote_object.h"


namespace Executor::Luau {
	class LuaPage : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		int BlockSize() const;
		int PageSize() const;
		int BusyBlocks() const;
		int FreeNext() const;

		LuaPage ListNext() const;
	};
}
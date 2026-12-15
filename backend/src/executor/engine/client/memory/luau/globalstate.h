#pragma once

#include "client/memory/remote_object.h"

namespace Executor::Luau {
	class LuaPage;
	class TValue;
	class LuaState;

	class GlobalState : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		uint8_t CurrentWhite() const;
		LuaPage AllGCOPages() const;
		TValue Registry() const;
		LuaState MainThread() const;

		void SetPtrEncActive(bool state) const;
		bool GetPtrEncActive() const;

		size_t GetGCThresold() const;
		void SetGCThresold(size_t thresold) const;

		void SetGCState(uint8_t state) const;
		uint8_t GetGCState() const;
	};
}
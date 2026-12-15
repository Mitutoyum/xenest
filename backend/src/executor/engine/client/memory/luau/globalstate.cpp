#include "luapage.h"
#include "globalstate.h"
#include "luastate.h"
#include "tvalue.h"

#include "client/memory/offsets.h"

namespace Executor::Luau {
	uint8_t GlobalState::CurrentWhite() const {
		return ReadFrom<uint8_t>(Offsets::GlobalState::CurrentWhite);
	}

	LuaPage GlobalState::AllGCOPages() const {
		return LuaPage(ReadFrom<uintptr_t>(Offsets::GlobalState::AllGCOPages), process);
	}

	TValue GlobalState::Registry() const {
		return TValue(address + Offsets::GlobalState::Registry, process);
	}

	LuaState GlobalState::MainThread() const {
		return LuaState(ReadFrom<uintptr_t>(Offsets::GlobalState::MainThread), process);
	}

	void GlobalState::SetPtrEncActive(bool state) const {
		WriteTo<uint8_t>(Offsets::GlobalState::PtrEncActive, state);
	}

	bool GlobalState::GetPtrEncActive() const {
		return ReadFrom<uint8_t>(Offsets::GlobalState::PtrEncActive) != 0;
	}

	size_t GlobalState::GetGCThresold() const {
		return ReadFrom<size_t>(Offsets::GlobalState::GCThresold);
	}

	void GlobalState::SetGCThresold(size_t thresold) const {
		WriteTo<size_t>(Offsets::GlobalState::GCThresold, thresold);
	}

	void GlobalState::SetGCState(uint8_t state) const {
		WriteTo<uint8_t>(Offsets::GlobalState::GCState, state);
	}

	uint8_t GlobalState::GetGCState() const {
		return ReadFrom<uint8_t>(Offsets::GlobalState::GCState);
	}
}
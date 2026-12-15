#include "luapage.h"
#include "client/memory/offsets.h"

namespace Executor::Luau {
	int LuaPage::BlockSize() const {
		return ReadFrom<int>(offsetof(Offsets::LuaPage, BlockSize));
	}
		
	int LuaPage::PageSize() const {
		return ReadFrom<int>(offsetof(Offsets::LuaPage, PageSize));
	}

	int LuaPage::BusyBlocks() const {
		return ReadFrom<int>(offsetof(Offsets::LuaPage, BusyBlocks));
	}

	int LuaPage::FreeNext() const {
		return ReadFrom<int>(offsetof(Offsets::LuaPage, FreeNext));
	}

	LuaPage LuaPage::ListNext() const {
		return LuaPage(ReadFrom<uintptr_t>(offsetof(Offsets::LuaPage, ListNext)), process);
	}
}
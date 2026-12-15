#include "localscript.h"

#include "client/memory/luau/luastate.h"
#include "client/memory/offsets.h"

namespace Executor::Roblox {
	std::string LocalScript::GetBytecode() const {
		if (!IsValid()) return "";

		uintptr_t embedded = ReadFrom<uintptr_t>(Offsets::LocalScript::Embedded);
		std::string bytecode = process->Read<std::string>(embedded + Offsets::ProtectedString::String);

		return bytecode;
	}

	void LocalScript::SetBytecode(const std::string& bytecode) {
		if (!IsValid()) return;

		uintptr_t embedded = ReadFrom<uintptr_t>(Offsets::LocalScript::Embedded);

		LPVOID new_bytecode_ptr = VirtualAllocEx(process->GetHandle(), nullptr, bytecode.size(), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
		if (!new_bytecode_ptr) {
			return;
		}

		SIZE_T bytes_written;
		if (!WriteProcessMemory(process->GetHandle(), new_bytecode_ptr, bytecode.data(), bytecode.size(), &bytes_written) || bytes_written != bytecode.size()) {
			VirtualFreeEx(process->GetHandle(), new_bytecode_ptr, 0, MEM_RELEASE);
			return;
		}

		uintptr_t original_bytecode_ptr = process->Read<uintptr_t>(embedded + Offsets::ProtectedString::String);
		uint64_t original_bytecode_size = process->Read<uint64_t>(embedded + Offsets::ProtectedString::Size);


		process->Write<uintptr_t>(embedded + Offsets::ProtectedString::String, reinterpret_cast<uintptr_t>(new_bytecode_ptr));
		process->Write<uint64_t>(embedded + Offsets::ProtectedString::Size, bytecode.size());

		if (old_bytecode.has_value()) {
			VirtualFreeEx(process->GetHandle(), reinterpret_cast<LPVOID>(original_bytecode_ptr), 0, MEM_RELEASE);
		}
		else {
			old_bytecode.emplace(std::make_pair(original_bytecode_ptr, original_bytecode_size));
		}
	}

	void LocalScript::RevertBytecode() {
		if (!old_bytecode.has_value()) {
			return;
		}

		uintptr_t embedded = ReadFrom<uintptr_t>(Offsets::LocalScript::Embedded);
		uintptr_t current_bytecode_ptr = process->Read<uintptr_t>(embedded + Offsets::ProtectedString::String);

		auto [old_bytecode_ptr, old_bytecode_size] = old_bytecode.value();

		process->Write<uintptr_t>(embedded + Offsets::ProtectedString::String, old_bytecode_ptr);
		process->Write<uint64_t>(embedded + Offsets::ProtectedString::Size, old_bytecode_size);

		VirtualFreeEx(process->GetHandle(), reinterpret_cast<LPVOID>(current_bytecode_ptr), 0, MEM_RELEASE);

		old_bytecode.reset();
	}

	
	Luau::LuaState LocalScript::Thread() const {
		uintptr_t threadnode = ReadFrom<uintptr_t>(Offsets::BaseScript::ThreadNode);

		if (!threadnode)
			return Luau::LuaState();

		uintptr_t weakthreadref = process->Read<uintptr_t>(threadnode + Offsets::Node::WeakThreadRef);
		uintptr_t liveluaref = process->Read<uintptr_t>(weakthreadref + Offsets::WeakThreadRef::LiveLuaRef);
		uintptr_t thread = process->Read<uintptr_t>(liveluaref + Offsets::LiveLuaRef::LuaState);

		return Luau::LuaState(thread, process);
	}
}
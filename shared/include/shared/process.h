#pragma once

#include <Windows.h>
#include <string>
#include <vector>

namespace Shared::Process {
    std::vector<uint32_t> FindProcessIds(const wchar_t* name);
    uintptr_t FindBaseAddress(uint32_t PID);
    HWND FindProcessWindow(uint32_t PID);
    HMODULE GetCurrentModule();
    bool IsProcessNamed(uint32_t PID, const std::wstring& name);
}
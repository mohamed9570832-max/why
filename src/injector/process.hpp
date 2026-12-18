#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <cstdint>

namespace Process {
DWORD FindByName(const wchar_t* exe_name);
HANDLE Open(DWORD pid);
void Close(HANDLE h);
uintptr_t GetModuleBase(HANDLE hProcess, const wchar_t* module_name);
}

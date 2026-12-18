#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <filesystem>

namespace Injector {

// Manual-map a DLL from disk into the target process.
// - Uses NtAllocateVirtualMemory / NtWriteVirtualMemory / NtProtectVirtualMemory
//   via the direct syscall layer.
// - Resolves imports itself (kernel32/user32/ntdll only).
// - Handles base relocations.
// - Calls the DLL's entry point on a new thread.
// - Does NOT register the module in PEB->Ldr.
bool ManualMap(HANDLE hProcess, const std::filesystem::path& dll_path);

}  // namespace Injector

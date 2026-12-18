#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <cstdint>
#include <string>

namespace Mem {

uintptr_t ModuleBase(const wchar_t* name);
uintptr_t PatternScan(uintptr_t base, const std::string& pattern, size_t scan_size = 0);
uintptr_t PatternScanRange(uintptr_t start, uintptr_t end, const std::string& pattern);

template <typename T>
bool Read(uintptr_t addr, T& out) {
    SIZE_T r = 0;
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(addr),
                             &out, sizeof(T), &r) && r == sizeof(T);
}

template <typename T>
bool Write(uintptr_t addr, const T& in) {
    SIZE_T w = 0;
    return WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<LPVOID>(addr),
                              &in, sizeof(T), &w) && w == sizeof(T);
}

inline uintptr_t VTable(uintptr_t obj) {
    uintptr_t vt = 0;
    Read(obj, vt);
    return vt;
}

inline uintptr_t ResolveVCall(uintptr_t obj, size_t index) {
    uintptr_t vt = VTable(obj);
    uintptr_t fn = 0;
    Read(vt + index * sizeof(uintptr_t), fn);
    return fn;
}

}  // namespace Mem

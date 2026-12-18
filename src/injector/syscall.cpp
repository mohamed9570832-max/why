// Direct syscall layer.
//
// The low-level syscall instruction lives in syscall.asm (MASM). This file
// builds the SSN table and exposes typed wrappers for the injector.

#include "injector/syscall.hpp"

#include <cstring>

// STATUS_UNSUCCESSFUL is defined in <ntstatus.h>, which conflicts with
// <winternl.h>. Define the one constant we need here.
#ifndef STATUS_UNSUCCESSFUL
#define STATUS_UNSUCCESSFUL ((NTSTATUS)0xC0000001L)
#endif

// Defined in syscall.asm.
extern "C" uint64_t RobRushSyscallDirect(
    void* a1, void* a2, void* a3, void* a4,
    void* a5, void* a6, uint32_t ssn);

namespace Syscall {

namespace {

uint32_t ExtractSSN(uintptr_t fn) {
    auto* p = reinterpret_cast<uint8_t*>(fn);
    if (p[0] == 0x4C && p[1] == 0x8B && p[2] == 0xD1 && p[3] == 0xB8) {
        uint32_t ssn = 0;
        std::memcpy(&ssn, p + 4, 4);
        return ssn;
    }
    for (int i = 0; i < 16; ++i) {
        if (p[i] == 0x4C && p[i + 1] == 0x8B && p[i + 2] == 0xD1 &&
            p[i + 3] == 0xB8) {
            uint32_t ssn = 0;
            std::memcpy(&ssn, p + i + 4, 4);
            return ssn;
        }
    }
    return 0;
}

uint32_t SafeSSN(const char* fn_name) {
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (!ntdll) return 0;
    auto fn = reinterpret_cast<uintptr_t>(GetProcAddress(ntdll, fn_name));
    if (!fn) return 0;
    return ExtractSSN(fn);
}

// Widen ULONG (32-bit) to void* (64-bit) without triggering C4312 warning.
inline void* UlongToPtr(ULONG v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}

}  // namespace

uint32_t GetSSN(const char* function_name) {
    return SafeSSN(function_name);
}

uint64_t Invoke(uint32_t ssn, void* a1, void* a2, void* a3, void* a4,
                void* a5, void* a6) {
    if (!ssn) return STATUS_UNSUCCESSFUL;
    return RobRushSyscallDirect(a1, a2, a3, a4, a5, a6, ssn);
}

// --- Typed wrappers ---

NTSTATUS NtAllocateVirtualMemory(HANDLE process, PVOID* base, ULONG_PTR zero_bits,
                                 PSIZE_T size, ULONG allocation_type, ULONG protect) {
    uint32_t ssn = SafeSSN("NtAllocateVirtualMemory");
    if (!ssn) return STATUS_UNSUCCESSFUL;

    return static_cast<NTSTATUS>(Invoke(
        ssn,
        process,
        base,
        reinterpret_cast<void*>(zero_bits),
        size,
        UlongToPtr(allocation_type),
        UlongToPtr(protect)
    ));
}

NTSTATUS NtWriteVirtualMemory(HANDLE process, PVOID base, PVOID buffer,
                              SIZE_T size, PSIZE_T bytes_written) {
    uint32_t ssn = SafeSSN("NtWriteVirtualMemory");
    if (!ssn) return STATUS_UNSUCCESSFUL;

    return static_cast<NTSTATUS>(Invoke(
        ssn,
        process,
        base,
        buffer,
        reinterpret_cast<void*>(size),
        bytes_written
    ));
}

NTSTATUS NtProtectVirtualMemory(HANDLE process, PVOID* base, PSIZE_T size,
                                ULONG new_protect, PULONG old_protect) {
    uint32_t ssn = SafeSSN("NtProtectVirtualMemory");
    if (!ssn) return STATUS_UNSUCCESSFUL;

    return static_cast<NTSTATUS>(Invoke(
        ssn,
        process,
        base,
        size,
        UlongToPtr(new_protect),
        old_protect
    ));
}

NTSTATUS NtFreeVirtualMemory(HANDLE process, PVOID* base, PSIZE_T size, ULONG free_type) {
    uint32_t ssn = SafeSSN("NtFreeVirtualMemory");
    if (!ssn) return STATUS_UNSUCCESSFUL;

    return static_cast<NTSTATUS>(Invoke(
        ssn,
        process,
        base,
        size,
        UlongToPtr(free_type)
    ));
}

NTSTATUS NtCreateThreadEx(PHANDLE thread, ACCESS_MASK access, PVOID obj_attr,
                          HANDLE process, PVOID start, PVOID arg,
                          ULONG flags, SIZE_T stack_zero, SIZE_T stack_size,
                          SIZE_T param_size, PVOID param) {
    // 11-arg syscall — goes through ntdll directly for v1.0.
    using Fn = NTSTATUS(NTAPI*)(PHANDLE, ACCESS_MASK, PVOID, HANDLE, PVOID, PVOID,
                                ULONG, SIZE_T, SIZE_T, SIZE_T, PVOID);
    auto fn = reinterpret_cast<Fn>(
        GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtCreateThreadEx"));
    if (!fn) return STATUS_UNSUCCESSFUL;
    return fn(thread, access, obj_attr, process, start, arg,
              flags, stack_zero, stack_size, param_size, param);
}

}  // namespace Syscall

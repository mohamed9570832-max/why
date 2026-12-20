#include "injector/injector.hpp"
#include "injector/syscall.hpp"

#include <Psapi.h>
#include <TlHelp32.h>
#include <cstring>
#include <fstream>
#include <vector>

#include <spdlog/spdlog.h>

namespace Injector {

namespace {

std::vector<uint8_t> ReadFileBytes(const std::filesystem::path& path) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return {};
    auto size = f.tellg();
    f.seekg(0);
    std::vector<uint8_t> buf(static_cast<size_t>(size));
    f.read(reinterpret_cast<char*>(buf.data()), size);
    return buf;
}

struct PEInfo {
    IMAGE_NT_HEADERS64* nt = nullptr;
    IMAGE_SECTION_HEADER* sections = nullptr;
    size_t size_of_image = 0;
    uintptr_t preferred_base = 0;
    bool has_reloc = false;
};

PEInfo ParsePE(std::vector<uint8_t>& bytes) {
    PEInfo info{};
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(bytes.data());
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return info;
    info.nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(bytes.data() + dos->e_lfanew);
    if (info.nt->Signature != IMAGE_NT_SIGNATURE) return info;

    info.sections = IMAGE_FIRST_SECTION(info.nt);
    info.size_of_image = info.nt->OptionalHeader.SizeOfImage;
    info.preferred_base = info.nt->OptionalHeader.ImageBase;
    info.has_reloc = info.nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC].Size != 0;
    return info;
}

uint32_t RvaToRaw(PEInfo& info, uint32_t rva) {
    for (WORD i = 0; i < info.nt->FileHeader.NumberOfSections; ++i) {
        const auto& s = info.sections[i];
        if (rva >= s.VirtualAddress && rva < s.VirtualAddress + s.Misc.VirtualSize) {
            return rva - s.VirtualAddress + s.PointerToRawData;
        }
    }
    return 0;
}

// Find a thread whose RIP sits inside RobloxPlayerBeta.exe, skipping ntdll
// (hijacking waiting threads inside ntdll causes crashes / freezes).
HANDLE FindHijackableThread(DWORD pid, uintptr_t mainBase, size_t mainSize,
                            uintptr_t ntdllBase, uintptr_t ntdllEnd) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return nullptr;

    THREADENTRY32 te{};
    te.dwSize = sizeof(te);

    HANDLE hThread = nullptr;

    if (Thread32First(snapshot, &te)) {
        do {
            if (te.th32OwnerProcessID != pid) continue;

            HANDLE h = OpenThread(THREAD_ALL_ACCESS, FALSE, te.th32ThreadID);
            if (!h) continue;

            CONTEXT ctx{};
            ctx.ContextFlags = CONTEXT_CONTROL;
            if (!GetThreadContext(h, &ctx)) {
                CloseHandle(h);
                continue;
            }

            uintptr_t rip = static_cast<uintptr_t>(ctx.Rip);

            // Skip threads sitting in ntdll (waiting threads).
            if (ntdllBase && rip >= ntdllBase && rip < ntdllEnd) {
                CloseHandle(h);
                continue;
            }

            // Prefer threads inside the main module.
            if (rip >= mainBase && rip < mainBase + mainSize) {
                spdlog::info("Found hijackable thread (TID {}): RIP = 0x{:X}",
                             te.th32ThreadID, rip);
                hThread = h;
                break;
            }

            CloseHandle(h);
        } while (Thread32Next(snapshot, &te));
    }

    CloseHandle(snapshot);
    return hThread;
}

}  // namespace

bool ManualMap(HANDLE hProcess, const std::filesystem::path& dll_path) {
    auto bytes = ReadFileBytes(dll_path);
    if (bytes.empty()) {
        spdlog::error("Could not read DLL: {}", dll_path.string());
        return false;
    }

    auto info = ParsePE(bytes);
    if (!info.nt) {
        spdlog::error("Invalid PE image");
        return false;
    }

    spdlog::info("Mapping image: size=0x{:x} base=0x{:x}",
                 info.size_of_image, info.preferred_base);

    // Phase 1: Allocate remote memory
    PVOID remote_base = nullptr;
    SIZE_T region_size = info.size_of_image;
    NTSTATUS status = Syscall::NtAllocateVirtualMemory(
        hProcess, &remote_base, 0, &region_size,
        MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (status != 0 || !remote_base) {
        spdlog::error("NtAllocateVirtualMemory failed: 0x{:x}", status);
        return false;
    }
    spdlog::info("Allocated at 0x{:p}", remote_base);

    // Phase 2: Copy PE headers
    SIZE_T written = 0;
    status = Syscall::NtWriteVirtualMemory(
        hProcess, remote_base, bytes.data(),
        info.nt->OptionalHeader.SizeOfHeaders, &written);
    if (status != 0) {
        spdlog::error("Header write failed: 0x{:x}", status);
        return false;
    }

    // Phase 3: Copy each section
    for (WORD i = 0; i < info.nt->FileHeader.NumberOfSections; ++i) {
        const auto& s = info.sections[i];
        if (!s.SizeOfRawData) continue;

        auto dst = reinterpret_cast<uint8_t*>(remote_base) + s.VirtualAddress;
        auto src = bytes.data() + s.PointerToRawData;

        status = Syscall::NtWriteVirtualMemory(
            hProcess, dst, const_cast<uint8_t*>(src),
            s.SizeOfRawData, &written);
        if (status != 0) {
            spdlog::error("Section copy failed: 0x{:x}", status);
            return false;
        }
    }
    spdlog::info("Copied {} sections", info.nt->FileHeader.NumberOfSections);

    // Phase 4: Apply relocations
    auto delta = reinterpret_cast<intptr_t>(remote_base) -
                 static_cast<intptr_t>(info.preferred_base);
    if (delta != 0 && info.has_reloc) {
        auto& rel_dir = info.nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
        auto rel_base = reinterpret_cast<uint8_t*>(remote_base) + rel_dir.VirtualAddress;
        auto rel_end  = rel_base + rel_dir.Size;

        for (auto p = rel_base; p < rel_end; ) {
            auto* block = reinterpret_cast<IMAGE_BASE_RELOCATION*>(p);
            auto count = (block->SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(WORD);
            auto* entries = reinterpret_cast<WORD*>(block + 1);
            auto block_dst = reinterpret_cast<uint8_t*>(remote_base) + block->VirtualAddress;

            for (WORD i = 0; i < count; ++i) {
                WORD type = entries[i] >> 12;
                WORD offset = entries[i] & 0xFFF;
                auto where = block_dst + offset;

                if (type == IMAGE_REL_BASED_DIR64) {
                    uint64_t val = 0;
                    ReadProcessMemory(hProcess, where, &val, sizeof(val), nullptr);
                    val += delta;
                    WriteProcessMemory(hProcess, where, &val, sizeof(val), nullptr);
                } else if (type == IMAGE_REL_BASED_HIGHLOW) {
                    uint32_t val = 0;
                    ReadProcessMemory(hProcess, where, &val, sizeof(val), nullptr);
                    val += static_cast<uint32_t>(delta);
                    WriteProcessMemory(hProcess, where, &val, sizeof(val), nullptr);
                }
            }
            p += block->SizeOfBlock;
        }
        spdlog::info("Applied relocations (delta: 0x{:x})", delta);
    } else {
        spdlog::info("Relocations skipped (delta=0 or no reloc dir)");
    }

    // Phase 5: Resolve imports
    {
        auto& imp_dir = info.nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
        if (imp_dir.Size) {
            uint32_t rva = imp_dir.VirtualAddress;
            int resolved = 0;
            while (true) {
                auto raw = RvaToRaw(info, rva);
                if (!raw) break;
                auto* desc = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(bytes.data() + raw);
                if (!desc->Name) break;

                auto name_raw = RvaToRaw(info, desc->Name);
                const char* dll_name = reinterpret_cast<const char*>(bytes.data() + name_raw);
                HMODULE local_mod = LoadLibraryA(dll_name);
                if (!local_mod) {
                    spdlog::error("Cannot load {}", dll_name);
                    return false;
                }

                auto thunk_rva = desc->FirstThunk;
                while (true) {
                    auto thunk_raw = RvaToRaw(info, thunk_rva);
                    if (!thunk_raw) break;
                    auto* thunk = reinterpret_cast<IMAGE_THUNK_DATA64*>(bytes.data() + thunk_raw);
                    if (!thunk->u1.Function) break;

                    auto func_raw = RvaToRaw(info, static_cast<uint32_t>(thunk->u1.AddressOfData));
                    auto* hint = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(bytes.data() + func_raw);
                    const char* func_name = reinterpret_cast<const char*>(hint->Name);

                    uintptr_t func_addr = reinterpret_cast<uintptr_t>(
                        GetProcAddress(local_mod, func_name));
                    if (!func_addr) {
                        spdlog::error("Unresolved: {}!{}", dll_name, func_name);
                        return false;
                    }

                    auto remote_thunk = reinterpret_cast<uint8_t*>(remote_base) + thunk_rva;
                    WriteProcessMemory(hProcess, remote_thunk, &func_addr, sizeof(func_addr), nullptr);
                    ++resolved;

                    thunk_rva += sizeof(IMAGE_THUNK_DATA64);
                }
                rva += sizeof(IMAGE_IMPORT_DESCRIPTOR);
            }
            spdlog::info("Imports resolved ({} functions)", resolved);
        }
    }

    // Phase 6: Reprotect sections
    for (WORD i = 0; i < info.nt->FileHeader.NumberOfSections; ++i) {
        const auto& s = info.sections[i];
        DWORD prot = PAGE_READONLY;
        if (s.Characteristics & IMAGE_SCN_MEM_EXECUTE) {
            prot = (s.Characteristics & IMAGE_SCN_MEM_WRITE)
                ? PAGE_EXECUTE_READWRITE : PAGE_EXECUTE_READ;
        } else if (s.Characteristics & IMAGE_SCN_MEM_WRITE) {
            prot = PAGE_READWRITE;
        } else if (s.Characteristics & IMAGE_SCN_MEM_READ) {
            prot = PAGE_READONLY;
        }

        auto dst = reinterpret_cast<uint8_t*>(remote_base) + s.VirtualAddress;
        SIZE_T sz = s.Misc.VirtualSize;
        ULONG old = 0;
        Syscall::NtProtectVirtualMemory(hProcess, reinterpret_cast<PVOID*>(&dst), &sz, prot, &old);
    }
    spdlog::info("Sections reprotected");

    // Phase 7: Thread hijack
    auto entry = reinterpret_cast<uintptr_t>(remote_base) + info.nt->OptionalHeader.AddressOfEntryPoint;
    if (entry == reinterpret_cast<uintptr_t>(remote_base)) {
        spdlog::error("No entry point");
        return false;
    }
    spdlog::info("Entry point at 0x{:X}", entry);

    // Find RobloxPlayerBeta.exe base + size, and ntdll range
    uintptr_t robloxBase = 0;
    size_t robloxSize = 0;
    HMODULE hMods[1024];
    DWORD cbNeeded = 0;
    if (EnumProcessModules(hProcess, hMods, sizeof(hMods), &cbNeeded)) {
        for (unsigned int i = 0; i < (cbNeeded / sizeof(HMODULE)); ++i) {
            wchar_t name[MAX_PATH];
            if (GetModuleBaseNameW(hProcess, hMods[i], name, MAX_PATH)) {
                if (wcscmp(name, L"RobloxPlayerBeta.exe") == 0) {
                    robloxBase = reinterpret_cast<uintptr_t>(hMods[i]);
                    MODULEINFO mi{};
                    if (GetModuleInformation(hProcess, hMods[i], &mi, sizeof(mi))) {
                        robloxSize = mi.SizeOfImage;
                    }
                    break;
                }
            }
        }
    }
    if (!robloxBase || !robloxSize) {
        spdlog::error("Could not locate RobloxPlayerBeta.exe");
        return false;
    }
    spdlog::info("Roblox base=0x{:X} size=0x{:X}", robloxBase, robloxSize);

    HMODULE ntdllLocal = GetModuleHandleW(L"ntdll.dll");
    uintptr_t ntdllBase = reinterpret_cast<uintptr_t>(ntdllLocal);
    // Approximate ntdll range (2 MB is enough for the .text section)
    uintptr_t ntdllEnd = ntdllBase + 0x200000;
    spdlog::info("ntdll range: 0x{:X} - 0x{:X}", ntdllBase, ntdllEnd);

    DWORD pid = GetProcessId(hProcess);
    spdlog::info("Searching for hijackable thread in PID {}...", pid);
    HANDLE hThread = FindHijackableThread(pid, robloxBase, robloxSize,
                                          ntdllBase, ntdllEnd);
    if (!hThread) {
        spdlog::error("No suitable thread found for hijacking");
        return false;
    }

    spdlog::info("Suspending thread...");
    if (SuspendThread(hThread) == static_cast<DWORD>(-1)) {
        spdlog::error("SuspendThread failed: {}", GetLastError());
        CloseHandle(hThread);
        return false;
    }

    CONTEXT ctx{};
    ctx.ContextFlags = CONTEXT_CONTROL;
    if (!GetThreadContext(hThread, &ctx)) {
        spdlog::error("GetThreadContext failed: {}", GetLastError());
        ResumeThread(hThread);
        CloseHandle(hThread);
        return false;
    }
    spdlog::info("Old RIP = 0x{:X}", static_cast<uintptr_t>(ctx.Rip));

    ctx.Rip = entry;
    if (!SetThreadContext(hThread, &ctx)) {
        spdlog::error("SetThreadContext failed: {}", GetLastError());
        ResumeThread(hThread);
        CloseHandle(hThread);
        return false;
    }
    spdlog::info("New RIP = 0x{:X}", entry);

    ResumeThread(hThread);
    CloseHandle(hThread);

    spdlog::info("Thread resumed. DllMain should be executing now.");
    return true;
}

}  // namespace Injector

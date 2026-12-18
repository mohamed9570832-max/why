#include "core/offset_scanner.hpp"
#include "utils/memory.hpp"

#include <mutex>
#include <string>
#include <vector>

namespace OffsetScanner {

namespace {

std::mutex g_mu;
uintptr_t g_luau_load = 0;

uintptr_t TryPatterns(uintptr_t base, const std::vector<std::string>& patterns) {
    for (const auto& p : patterns) {
        auto addr = Mem::PatternScan(base, p);
        if (addr) return addr;
    }
    return 0;
}

}  // namespace

uintptr_t ScanForScriptContext() {
    static const std::vector<std::string> patterns = {
        "48 8B 0D ? ? ? ? 48 8B 01 FF 90 ? ? ? ? 48 8B D8",
        "48 8B 0D ? ? ? ? 48 8B 01 FF 90 ? ? ? ? 48 85 C0",
        "48 8B 0D ? ? ? ? 48 8B 41 08 48 8B 88 ? ? ? ?",
    };
    return TryPatterns(Mem::ModuleBase(L"RobloxPlayerBeta.exe"), patterns);
}

uintptr_t ScanForTaskScheduler() {
    static const std::vector<std::string> patterns = {
        "48 8B 05 ? ? ? ? 48 8B 88 ? ? ? ? 48 85 C9 74 ? 48 8B 01 FF 50 ? 84 C0",
        "48 8B 05 ? ? ? ? 48 8B 88 ? ? ? ? 48 89 4C 24 ? 48 8B 01",
    };
    auto addr = TryPatterns(Mem::ModuleBase(L"RobloxPlayerBeta.exe"), patterns);
    if (!addr) return 0;
    auto disp = *reinterpret_cast<int32_t*>(addr + 3);
    return addr + 7 + disp;
}

uintptr_t ScanForLuauLoad() {
    static const std::vector<std::string> patterns = {
        "40 53 48 83 EC 30 48 8B D9 48 8B 49 18",
        "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC ? 48 8B D9",
        "48 89 5C 24 ? 55 56 57 48 83 EC ? 48 8B D9 48 8B 49 18",
    };
    return TryPatterns(Mem::ModuleBase(L"RobloxPlayerBeta.exe"), patterns);
}

uintptr_t LuauLoadAddress() {
    std::lock_guard<std::mutex> lock(g_mu);
    if (!g_luau_load) g_luau_load = ScanForLuauLoad();
    return g_luau_load;
}

uintptr_t LuaNewThreadAddress() {
    static uintptr_t cached = 0;
    if (cached) return cached;
    static const std::vector<std::string> patterns = {
        "48 89 5C 24 ? 55 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 ? ? ? ? 48 81 EC ? ? ? ? 48 8B DA",
    };
    cached = TryPatterns(Mem::ModuleBase(L"RobloxPlayerBeta.exe"), patterns);
    return cached;
}

uint32_t ScriptContextDataModelOffset() {
    static const std::vector<std::string> patterns = {
        "48 8B 81 ? ? ? ? 48 85 C0 74 05 48 8B 40",
    };
    auto addr = TryPatterns(Mem::ModuleBase(L"RobloxPlayerBeta.exe"), patterns);
    if (!addr) return 0;
    return *reinterpret_cast<uint32_t*>(addr + 3);
}

uint32_t ScriptsRunningListOffset() {
    static const std::vector<std::string> patterns = {
        "48 8D 8B ? ? ? ? 48 8B 01 FF 90 ? ? ? ? 48 8D 8B ? ? ? ?",
    };
    auto addr = TryPatterns(Mem::ModuleBase(L"RobloxPlayerBeta.exe"), patterns);
    if (!addr) return 0;
    return *reinterpret_cast<uint32_t*>(addr + 3);
}

void Invalidate() {
    std::lock_guard<std::mutex> lock(g_mu);
    g_luau_load = 0;
}

}  // namespace OffsetScanner

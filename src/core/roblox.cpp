#include "core/roblox.hpp"
#include "core/console.hpp"
#include "core/offset_scanner.hpp"
#include "utils/memory.hpp"

#include <string>

namespace Roblox {

uintptr_t g_base = 0;
uintptr_t g_script_context = 0;
uintptr_t g_task_scheduler = 0;
uintptr_t g_datamodel = 0;
uintptr_t g_lua_state = 0;

uintptr_t FindScriptContext() {
    g_base = Mem::ModuleBase(L"RobloxPlayerBeta.exe");
    if (!g_base) {
        Console::Error("RobloxPlayerBeta.exe not loaded in this process");
        return 0;
    }

    auto addr = OffsetScanner::ScanForScriptContext();
    if (!addr) {
        Console::Error("ScriptContext pattern scan failed (unsupported build?)");
        return 0;
    }

    auto disp = *reinterpret_cast<int32_t*>(addr + 3);
    g_script_context = addr + 7 + disp;
    Console::Info("ScriptContext: found");
    return g_script_context;
}

uintptr_t GetDataModel(uintptr_t script_context) {
    auto off = OffsetScanner::ScriptContextDataModelOffset();
    if (!off) return 0;

    uintptr_t dm = 0;
    Mem::Read(script_context + off, dm);
    return dm;
}

bool DeriveState(uintptr_t script_context) {
    if (!script_context) return false;
    g_task_scheduler = OffsetScanner::ScanForTaskScheduler();

    g_datamodel = GetDataModel(script_context);
    if (!g_datamodel) {
        Console::Warn("DataModel derivation failed (offset may be stale)");
    }
    return true;
}

uintptr_t AcquireLuaState() {
    auto list_off = OffsetScanner::ScriptsRunningListOffset();
    if (!list_off) return 0;

    uintptr_t list = 0;
    Mem::Read(g_script_context + list_off, list);
    if (!list) return 0;

    uintptr_t entry = 0;
    Mem::Read(list, entry);
    if (!entry) return 0;

    uintptr_t L = 0;
    Mem::Read(entry, L);
    return L;
}

uintptr_t GameDataModel() { return g_datamodel; }

}  // namespace Roblox

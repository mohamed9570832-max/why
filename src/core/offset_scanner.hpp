#pragma once

#include <cstdint>

namespace OffsetScanner {
uintptr_t ScanForScriptContext();
uintptr_t ScanForTaskScheduler();
uintptr_t ScanForLuauLoad();
uint32_t ScriptContextDataModelOffset();
uint32_t ScriptsRunningListOffset();
uintptr_t LuauLoadAddress();
uintptr_t LuaNewThreadAddress();
void Invalidate();
}

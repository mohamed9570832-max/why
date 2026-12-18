#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <cstdint>

namespace Roblox {

extern uintptr_t g_base;
extern uintptr_t g_script_context;
extern uintptr_t g_task_scheduler;
extern uintptr_t g_datamodel;
extern uintptr_t g_lua_state;

uintptr_t FindScriptContext();
bool DeriveState(uintptr_t script_context);
uintptr_t AcquireLuaState();
uintptr_t GetDataModel(uintptr_t script_context);
uintptr_t GameDataModel();

}  // namespace Roblox

#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <cstdint>

namespace Hooks {
bool InstallAll();
void RemoveAll();
void ToggleOverlay();
bool IsOverlayVisible();
uintptr_t CapturedLuaState();
}

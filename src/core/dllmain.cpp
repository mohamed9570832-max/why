// RobRush.dll — DllMain.
//
// On DLL_PROCESS_ATTACH we spawn a detached thread that runs the full init
// sequence. We must NOT do work inside DllMain because we'll be calling
// LoadLibrary / hooking / etc., which the loader lock would deadlock.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <thread>

namespace RobRush { void Init(); }

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        std::thread(RobRush::Init).detach();
    }
    return TRUE;
}

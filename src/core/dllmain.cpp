// RobRush.dll — DllMain.
//
// On DLL_PROCESS_ATTACH we spawn a detached thread that runs the full init
// sequence. A MessageBox confirms that DllMain actually ran — useful for
// diagnosing injection failures.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <thread>

namespace RobRush { void Init(); }

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        MessageBoxW(nullptr,
                    L"RobRush DllMain executed!\n\nThe DLL was successfully injected.\nIf the GUI does not appear, the problem is in the hooks.",
                    L"RobRush — DLL Loaded",
                    MB_OK | MB_ICONINFORMATION);
        std::thread(RobRush::Init).detach();
    }
    return TRUE;
}

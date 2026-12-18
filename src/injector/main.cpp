// RobRush.exe — launcher / manual-map injector entry.
//
// Responsibilities:
//   1. Ensure admin + target process (RobloxPlayerBeta.exe) is running.
//   2. Manual-map RobRush.dll into the target via syscall-based primitives.
//   3. Exit cleanly (the injected DLL takes over from there).

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <chrono>
#include <filesystem>
#include <thread>

// spdlog bundles fmt and re-exports the fmt namespace. Using this header
// keeps us independent of a separate fmt port.
#include <spdlog/fmt/fmt.h>
#include <spdlog/spdlog.h>

#include "injector/injector.hpp"
#include "injector/process.hpp"

namespace fs = std::filesystem;

static constexpr const wchar_t* kTargetProcess = L"RobloxPlayerBeta.exe";

static bool IsAdmin() {
    SID_IDENTIFIER_AUTHORITY ntAuth = SECURITY_NT_AUTHORITY;
    PSID adminGroup = nullptr;
    if (!AllocateAndInitializeSid(&ntAuth, 2, SECURITY_BUILTIN_DOMAIN_RID,
                                  DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0,
                                  &adminGroup)) {
        return false;
    }
    BOOL isAdmin = FALSE;
    CheckTokenMembership(nullptr, adminGroup, &isAdmin);
    FreeSid(adminGroup);
    return isAdmin != FALSE;
}

static fs::path GetExeDir() {
    wchar_t buf[MAX_PATH];
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    return fs::path(buf).parent_path();
}

int wmain(int, wchar_t**) {
    SetConsoleOutputCP(CP_UTF8);

    // spdlog default logger — route to console with colors.
    spdlog::set_pattern("[%T] [%^%l%$] %v");
    spdlog::flush_on(spdlog::level::info);
    spdlog::set_level(spdlog::level::info);

    fmt::print("RobRush v1.0.0 — Roblox Executor\n\n");

    if (!IsAdmin()) {
        spdlog::error("Administrator privileges required. Relaunch as admin.");
        return 1;
    }

    auto dll_path = GetExeDir() / L"RobRush.dll";
    if (!fs::exists(dll_path)) {
        spdlog::error("RobRush.dll not found at: {}", dll_path.string());
        spdlog::info("Place RobRush.exe and RobRush.dll in the same directory.");
        return 1;
    }
    spdlog::info("DLL: {}", dll_path.string());

    spdlog::info("Searching for RobloxPlayerBeta.exe...");
    DWORD pid = 0;
    for (int attempt = 0; attempt < 60 && pid == 0; ++attempt) {
        pid = Process::FindByName(kTargetProcess);
        if (pid == 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
    }
    if (pid == 0) {
        spdlog::error("Roblox process not found. Start Roblox first.");
        return 1;
    }
    spdlog::info("Found Roblox (pid {})", pid);

    HANDLE hProcess = Process::Open(pid);
    if (!hProcess) {
        spdlog::error("OpenProcess failed: {}", GetLastError());
        return 1;
    }
    spdlog::info("Opened process handle");

    spdlog::info("Mapping {} into target...", dll_path.filename().string());
    bool ok = Injector::ManualMap(hProcess, dll_path);
    Process::Close(hProcess);

    if (!ok) {
        spdlog::error("Injection failed");
        return 1;
    }

    spdlog::info("Injection complete.");
    spdlog::info("Press INSERT in-game to toggle the RobRush overlay.");
    return 0;
}

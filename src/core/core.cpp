#include "core/core.hpp"
#include "core/console.hpp"
#include "core/hooks.hpp"
#include "core/roblox.hpp"
#include "utils/config.hpp"

#include <chrono>
#include <thread>

namespace RobRush {

void Init() {
    Console::Allocate();
    Console::Info("RobRush.dll loaded into Roblox");

    Config::Load();

    std::this_thread::sleep_for(std::chrono::milliseconds(1500));

    Console::Info("Locating ScriptContext...");
    auto sc = Roblox::FindScriptContext();
    if (sc) {
        Console::Info("ScriptContext resolved");
        Roblox::DeriveState(sc);
    } else {
        Console::Warn("ScriptContext not found (unsupported build?)");
    }

    Console::Info("Installing hooks...");
    if (!Hooks::InstallAll()) {
        Console::Error("Hook install failed; overlay will not appear");
        return;
    }
    Console::Info("Hooks installed");

    Console::Info("Waiting for a Lua state (first script execution)...");
    Console::Info("Press INSERT to toggle the overlay");
}

}  // namespace RobRush

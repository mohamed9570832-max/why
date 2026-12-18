#include "unc/environment.hpp"
#include "core/console.hpp"
#include "core/hooks.hpp"
#include "unc/lua.hpp"
#include "unc/unc_functions.hpp"

namespace Environment {

void Initialize(uintptr_t lua_state) {
    Console::Info("Initializing UNC environment");

    if (!Luau::Resolve()) {
        Console::Error("Luau API resolution failed — scripts will not execute");
        Console::Error("Add patterns to src/unc/lua_api.cpp for your Roblox build");
    }

    UnC::RegisterAllFunctions(lua_state);
    Console::Info("UNC environment ready");
}

bool ExecuteString(const std::string& source, const std::string& chunkname) {
    auto L = Hooks::CapturedLuaState();
    if (!L) {
        Console::Warn("ExecuteString: no Lua state captured yet");
        return false;
    }
    UnC::ExecuteScript(source, chunkname);
    return true;
}

}  // namespace Environment

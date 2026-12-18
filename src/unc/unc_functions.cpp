#include "unc/unc_functions.hpp"
#include "core/console.hpp"
#include "core/hooks.hpp"
#include "core/roblox.hpp"
#include "unc/closure_utils.hpp"
#include "unc/lua.hpp"

#include <string>

namespace UnC {

namespace {

int unc_checkcaller(lua_State* L) {
    return ClosureUtils::PushBool(L, true);
}

int unc_getidentity(lua_State* L) {
    return ClosureUtils::PushNumber(L, 8);
}

int unc_setidentity(lua_State* L) {
    return 0;
}

int unc_getgenv(lua_State* L) {
    return ClosureUtils::PushGlobalEnv(L);
}

int unc_getrenv(lua_State* L) {
    return ClosureUtils::PushGlobalEnv(L);
}

int unc_getreg(lua_State* L) { return ClosureUtils::PushRegistry(L); }
int unc_getgc(lua_State* L) { return ClosureUtils::PushGC(L); }
int unc_loadstring(lua_State* L) { return ClosureUtils::LoadString(L); }
int unc_require(lua_State* L) { return ClosureUtils::Require(L); }
int unc_getfenv(lua_State* L) { return ClosureUtils::GetFenv(L); }
int unc_setfenv(lua_State* L) { return ClosureUtils::SetFenv(L); }
int unc_getsenv(lua_State* L) { return ClosureUtils::GetScriptEnv(L); }
int unc_getrawmetatable(lua_State* L) { return ClosureUtils::GetRawMetatable(L); }
int unc_setrawmetatable(lua_State* L) { return ClosureUtils::SetRawMetatable(L); }
int unc_hookmetamethod(lua_State* L) { return ClosureUtils::HookMetamethod(L); }
int unc_hookfunction(lua_State* L) { return ClosureUtils::HookFunction(L); }
int unc_newcclosure(lua_State* L) { return ClosureUtils::NewCClosure(L); }
int unc_iscclosure(lua_State* L) { return ClosureUtils::IsCClosure(L); }
int unc_islclosure(lua_State* L) { return ClosureUtils::IsLClosure(L); }
int unc_getnamecallmethod(lua_State* L) { return ClosureUtils::GetNameCallMethod(L); }
int unc_setnamecallmethod(lua_State* L) { return ClosureUtils::SetNameCallMethod(L); }
int unc_getinstances(lua_State* L) { return ClosureUtils::GetInstances(L); }
int unc_getnilinstances(lua_State* L) { return ClosureUtils::GetNilInstances(L); }
int unc_getconnections(lua_State* L) { return ClosureUtils::GetConnections(L); }
int unc_firesignal(lua_State* L) { return ClosureUtils::FireSignal(L); }
int unc_fireclickdetector(lua_State* L) {
    Console::Warn("fireclickdetector: offset not calibrated");
    return ClosureUtils::PushNil(L);
}
int unc_firetouchinterest(lua_State* L) {
    Console::Warn("firetouchinterest: offset not calibrated");
    return ClosureUtils::PushNil(L);
}
int unc_readfile(lua_State* L) { return ClosureUtils::ReadFile(L); }
int unc_writefile(lua_State* L) { return ClosureUtils::WriteFile(L); }
int unc_appendfile(lua_State* L) { return ClosureUtils::AppendFile(L); }
int unc_isfile(lua_State* L) { return ClosureUtils::IsFile(L); }
int unc_delfile(lua_State* L) { return ClosureUtils::DelFile(L); }
int unc_listfiles(lua_State* L) { return ClosureUtils::ListFiles(L); }
int unc_makefolder(lua_State* L) { return ClosureUtils::MakeFolder(L); }
int unc_delfolder(lua_State* L) { return ClosureUtils::DelFolder(L); }
int unc_identifyexecutor(lua_State* L) { return ClosureUtils::PushString(L, "RobRush"); }
int unc_getexecutorname(lua_State* L) { return ClosureUtils::PushString(L, "RobRush"); }
int unc_gethui(lua_State* L) { return ClosureUtils::GetHui(L); }
int unc_cloneref(lua_State* L) { return ClosureUtils::CloneRef(L); }
int unc_http_request(lua_State* L) { return ClosureUtils::HttpRequest(L); }
int unc_request(lua_State* L) { return ClosureUtils::HttpRequest(L); }
int unc_print(lua_State* L) { return ClosureUtils::Print(L, false); }
int unc_warn(lua_State* L) { return ClosureUtils::Print(L, true); }

int unc_getthreadidentity(lua_State* L) {
    return ClosureUtils::PushNumber(L, 8);
}

int unc_getthreadcontext(lua_State* L) {
    return ClosureUtils::PushNumber(L, 8);
}

int unc_setthreadidentity(lua_State* L) { return 0; }
int unc_setthreadcontext(lua_State* L) { return 0; }

int unc_isreadonly(lua_State* L) {
    return ClosureUtils::PushBool(L, false);
}

int unc_setreadonly(lua_State* L) { return 0; }

int unc_getscriptclosure(lua_State* L) {
    Console::Warn("getscriptclosure: requires Proto access");
    return ClosureUtils::PushNil(L);
}

int unc_decompile(lua_State* L) {
    Console::Warn("decompile: requires Proto deserializer");
    return ClosureUtils::PushNil(L);
}

int unc_getscriptbytecode(lua_State* L) {
    Console::Warn("getscriptbytecode: requires Proto access");
    return ClosureUtils::PushNil(L);
}

int unc_getloadedmodules(lua_State* L) {
    Console::Warn("getloadedmodules: requires module table traversal");
    if (Luau::Get().createtable) Luau::Get().createtable(L, 0, 0);
    else Luau::PushNil(L);
    return 1;
}

int unc_getrunningscripts(lua_State* L) {
    Console::Warn("getrunningscripts: requires ScriptsRunning walk");
    if (Luau::Get().createtable) Luau::Get().createtable(L, 0, 0);
    else Luau::PushNil(L);
    return 1;
}

int unc_islclosure_quiet(lua_State* L) { return ClosureUtils::IsLClosure(L); }

int unc_isluau(lua_State* L) { return ClosureUtils::PushBool(L, true); }

int unc_getcallingscript(lua_State* L) {
    Console::Warn("getcallingscript: requires Debug stack walk");
    return ClosureUtils::PushNil(L);
}

int unc_getrenderproperty(lua_State* L) {
    Console::Warn("getrenderproperty: requires RenderView offsets");
    return ClosureUtils::PushNil(L);
}

int unc_setrenderproperty(lua_State* L) {
    Console::Warn("setrenderproperty: requires RenderView offsets");
    return 0;
}

int unc_gethiddenproperty(lua_State* L) {
    Console::Warn("gethiddenproperty: requires per-class property tables");
    return ClosureUtils::PushNil(L);
}

int unc_sethiddenproperty(lua_State* L) {
    Console::Warn("sethiddenproperty: requires per-class property tables");
    return ClosureUtils::PushBool(L, false);
}

int unc_setscriptable(lua_State* L) { return 0; }

int unc_getspecialinfo(lua_State* L) {
    if (Luau::Get().createtable) Luau::Get().createtable(L, 0, 0);
    else Luau::PushNil(L);
    return 1;
}

struct FuncDef {
    const char* name;
    int (*fn)(lua_State*);
};

static const FuncDef g_functions[] = {
    {"checkcaller",             unc_checkcaller},
    {"getidentity",             unc_getidentity},
    {"setidentity",             unc_setidentity},
    {"getthreadidentity",       unc_getthreadidentity},
    {"getthreadcontext",        unc_getthreadcontext},
    {"setthreadidentity",       unc_setthreadidentity},
    {"setthreadcontext",        unc_setthreadcontext},

    {"getgenv",                 unc_getgenv},
    {"getrenv",                 unc_getrenv},
    {"getreg",                  unc_getreg},
    {"getgc",                   unc_getgc},

    {"loadstring",              unc_loadstring},
    {"require",                 unc_require},
    {"getfenv",                 unc_getfenv},
    {"setfenv",                 unc_setfenv},
    {"getsenv",                 unc_getsenv},

    {"getrawmetatable",         unc_getrawmetatable},
    {"setrawmetatable",         unc_setrawmetatable},
    {"hookmetamethod",          unc_hookmetamethod},
    {"hookfunction",            unc_hookfunction},
    {"newcclosure",             unc_newcclosure},
    {"iscclosure",              unc_iscclosure},
    {"islclosure",              unc_islclosure},

    {"getnamecallmethod",       unc_getnamecallmethod},
    {"setnamecallmethod",       unc_setnamecallmethod},

    {"getinstances",            unc_getinstances},
    {"getnilinstances",         unc_getnilinstances},
    {"getconnections",          unc_getconnections},
    {"firesignal",              unc_firesignal},
    {"fireclickdetector",       unc_fireclickdetector},
    {"firetouchinterest",       unc_firetouchinterest},
    {"getloadedmodules",        unc_getloadedmodules},
    {"getrunningscripts",       unc_getrunningscripts},
    {"getcallingscript",        unc_getcallingscript},
    {"gethiddenproperty",       unc_gethiddenproperty},
    {"sethiddenproperty",       unc_sethiddenproperty},
    {"setscriptable",           unc_setscriptable},
    {"getspecialinfo",          unc_getspecialinfo},
    {"getrenderproperty",       unc_getrenderproperty},
    {"setrenderproperty",       unc_setrenderproperty},
    {"getscriptclosure",        unc_getscriptclosure},
    {"decompile",               unc_decompile},
    {"getscriptbytecode",       unc_getscriptbytecode},
    {"isreadonly",              unc_isreadonly},
    {"setreadonly",             unc_setreadonly},

    {"readfile",                unc_readfile},
    {"writefile",               unc_writefile},
    {"appendfile",              unc_appendfile},
    {"isfile",                  unc_isfile},
    {"delfile",                 unc_delfile},
    {"listfiles",               unc_listfiles},
    {"makefolder",              unc_makefolder},
    {"delfolder",               unc_delfolder},

    {"http_request",            unc_http_request},
    {"request",                 unc_request},

    {"identifyexecutor",        unc_identifyexecutor},
    {"getexecutorname",         unc_getexecutorname},

    {"gethui",                  unc_gethui},
    {"cloneref",                unc_cloneref},

    {"isluau",                  unc_isluau},

    {"print",                   unc_print},
    {"warn",                    unc_warn},
};

}  // namespace

void RegisterAllFunctions(uintptr_t L) {
    auto* lua = reinterpret_cast<lua_State*>(L);

    for (const auto& f : g_functions) {
        ClosureUtils::RegisterCFunction(lua, f.name, f.fn);
    }

    Console::Info(std::string("Registered ") +
                  std::to_string(sizeof(g_functions) / sizeof(g_functions[0])) +
                  " UNC functions");
}

void ExecuteScript(const std::string& source, const std::string& chunkname) {
    auto L = Hooks::CapturedLuaState();
    if (!L) {
        Console::Warn("ExecuteScript: no Lua state captured");
        return;
    }

    ClosureUtils::ExecuteChunk(
        reinterpret_cast<lua_State*>(L),
        source, chunkname
    );
}

}  // namespace UnC

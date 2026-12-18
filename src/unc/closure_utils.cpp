#include "unc/closure_utils.hpp"
#include "core/console.hpp"
#include "unc/fs.hpp"
#include "unc/http.hpp"

#include <cstring>
#include <sstream>

namespace ClosureUtils {

int PushNil(lua_State* L) { Luau::PushNil(L); return 1; }
int PushBool(lua_State* L, bool b) { Luau::PushBool(L, b); return 1; }
int PushNumber(lua_State* L, double n) { Luau::PushNumber(L, n); return 1; }
int PushString(lua_State* L, const char* s) { Luau::PushString(L, s ? s : ""); return 1; }

int PushGlobalEnv(lua_State* L) {
    return GetFenv(L);
}

int PushRegistry(lua_State* L) {
    if (Luau::Get().createtable) Luau::Get().createtable(L, 0, 0);
    else Luau::PushNil(L);
    return 1;
}

int PushGC(lua_State* L) {
    Console::Warn("getgc: not yet calibrated for this build");
    if (Luau::Get().createtable) Luau::Get().createtable(L, 0, 0);
    else Luau::PushNil(L);
    return 1;
}

int NewCClosure(lua_State* L) {
    auto& api = Luau::Get();
    if (api.pushvalue) api.pushvalue(L, 1);
    else Luau::PushNil(L);
    return 1;
}

int IsCClosure(lua_State* L) {
    auto& api = Luau::Get();
    if (api.iscfunction) {
        int r = api.iscfunction(L, 1);
        return PushBool(L, r != 0);
    }
    return PushBool(L, false);
}

int IsLClosure(lua_State* L) {
    auto& api = Luau::Get();
    if (api.isclosure && api.iscfunction) {
        int is_lua = api.isclosure(L, 1);
        int is_c = api.iscfunction(L, 1);
        return PushBool(L, is_lua && !is_c);
    }
    return PushBool(L, true);
}

int HookFunction(lua_State* L) {
    Console::Warn("hookfunction: requires closure introspection offsets");
    return PushNil(L);
}

int GetRawMetatable(lua_State* L) {
    Console::Warn("getrawmetatable: requires RawMetatable offsets");
    return PushNil(L);
}

int SetRawMetatable(lua_State* L) {
    Console::Warn("setrawmetatable: requires RawMetatable offsets");
    return 0;
}

int HookMetamethod(lua_State* L) {
    Console::Warn("hookmetamethod: requires metamethod table offsets");
    return PushNil(L);
}

int GetNameCallMethod(lua_State* L) {
    Console::Warn("getnamecallmethod: requires namecall hook state");
    return PushString(L, "");
}

int SetNameCallMethod(lua_State* L) {
    Console::Warn("setnamecallmethod: requires namecall hook state");
    return 0;
}

int LoadString(lua_State* L) {
    auto& api = Luau::Get();
    auto source = Luau::GetStringOrEmpty(L, 1);
    auto name = Luau::GetStringOrEmpty(L, 2);
    if (name.empty()) name = "=loadstring";

    if (api.loadbuffer) {
        int status = api.loadbuffer(L, source.c_str(), source.size(), name.c_str());
        if (status != 0) {
            size_t len = 0;
            const char* err = api.tolstring ? api.tolstring(L, -1, &len) : nullptr;
            Console::Error(std::string("loadstring: ") + (err ? err : "compile error"));
            if (api.pushnil) api.pushnil(L);
            return 1;
        }
        return 1;
    }

    Luau::PushNil(L);
    return 1;
}

int Require(lua_State* L) {
    Console::Warn("require: not implemented");
    Luau::PushNil(L);
    return 1;
}

int GetFenv(lua_State* L) {
    auto& api = Luau::Get();
    if (api.getglobal) {
        api.getglobal(L, "_G");
        return 1;
    }
    Luau::PushNil(L);
    return 1;
}

int SetFenv(lua_State* L) {
    Console::Warn("setfenv: requires environment pointer access");
    return 0;
}

int GetScriptEnv(lua_State* L) {
    Console::Warn("getsenv: requires script-to-env mapping");
    return PushNil(L);
}

void ExecuteChunk(lua_State* L, const std::string& source, const std::string& chunkname) {
    Luau::Execute(L, source, chunkname);
}

int GetInstances(lua_State* L) {
    Console::Warn("getinstances: requires DataModel traversal offsets");
    if (Luau::Get().createtable) Luau::Get().createtable(L, 0, 0);
    else Luau::PushNil(L);
    return 1;
}

int GetNilInstances(lua_State* L) {
    Console::Warn("getnilinstances: requires DataModel traversal offsets");
    if (Luau::Get().createtable) Luau::Get().createtable(L, 0, 0);
    else Luau::PushNil(L);
    return 1;
}

int GetConnections(lua_State* L) {
    Console::Warn("getconnections: requires Signal internals");
    if (Luau::Get().createtable) Luau::Get().createtable(L, 0, 0);
    else Luau::PushNil(L);
    return 1;
}

int FireSignal(lua_State* L) {
    Console::Warn("firesignal: requires Signal internals");
    return 0;
}

int GetHui(lua_State* L) {
    Console::Warn("gethui: requires CoreGui offsets");
    if (Luau::Get().createtable) Luau::Get().createtable(L, 0, 0);
    else Luau::PushNil(L);
    return 1;
}

int CloneRef(lua_State* L) {
    Console::Warn("cloneref: requires Instance pointer table");
    auto& api = Luau::Get();
    if (api.pushvalue) api.pushvalue(L, 1);
    else Luau::PushNil(L);
    return 1;
}

int ReadFile(lua_State* L) {
    auto path = Luau::GetStringOrEmpty(L, 1);
    if (path.empty()) {
        Luau::PushNil(L);
        return 1;
    }
    auto content = FS::Read(path);
    if (!content) {
        Luau::PushNil(L);
        return 1;
    }
    Luau::PushString(L, *content);
    return 1;
}

int WriteFile(lua_State* L) {
    auto path = Luau::GetStringOrEmpty(L, 1);
    auto content = Luau::GetStringOrEmpty(L, 2);
    if (path.empty()) return 0;
    FS::Write(path, content);
    return 0;
}

int AppendFile(lua_State* L) {
    auto path = Luau::GetStringOrEmpty(L, 1);
    auto content = Luau::GetStringOrEmpty(L, 2);
    if (path.empty()) return 0;
    FS::Append(path, content);
    return 0;
}

int IsFile(lua_State* L) {
    auto path = Luau::GetStringOrEmpty(L, 1);
    return PushBool(L, !path.empty() && FS::Exists(path));
}

int DelFile(lua_State* L) {
    auto path = Luau::GetStringOrEmpty(L, 1);
    return PushBool(L, !path.empty() && FS::Delete(path));
}

int ListFiles(lua_State* L) {
    auto path = Luau::GetStringOrEmpty(L, 1);
    auto entries = FS::List(path);

    auto& api = Luau::Get();
    if (!api.createtable || !api.rawset) {
        Luau::PushNil(L);
        return 1;
    }
    api.createtable(L, static_cast<int>(entries.size()), 0);
    for (size_t i = 0; i < entries.size(); ++i) {
        Luau::PushNumber(L, static_cast<double>(i + 1));
        Luau::PushString(L, entries[i]);
        api.rawset(L, -3);
    }
    return 1;
}

int MakeFolder(lua_State* L) {
    auto path = Luau::GetStringOrEmpty(L, 1);
    if (!path.empty()) FS::MakeFolder(path);
    return 0;
}

int DelFolder(lua_State* L) {
    auto path = Luau::GetStringOrEmpty(L, 1);
    return PushBool(L, !path.empty() && FS::DelFolder(path));
}

int HttpRequest(lua_State* L) {
    auto& api = Luau::Get();

    if (!api.getfield || !api.createtable) {
        Luau::PushNil(L);
        return 1;
    }

    HTTP::Request req;
    if (Luau::GetType(L, 1) == 5 /* LUA_TTABLE */) {
        api.getfield(L, 1, "Url");
        req.url = Luau::GetStringOrEmpty(L, -1);
        api.settop(L, -2);

        api.getfield(L, 1, "Method");
        auto method = Luau::GetStringOrEmpty(L, -1);
        if (!method.empty()) req.method = method;
        api.settop(L, -2);

        api.getfield(L, 1, "Body");
        req.body = Luau::GetStringOrEmpty(L, -1);
        api.settop(L, -2);
    } else {
        req.url = Luau::GetStringOrEmpty(L, 1);
        auto method = Luau::GetStringOrEmpty(L, 2);
        if (!method.empty()) req.method = method;
        req.body = Luau::GetStringOrEmpty(L, 3);
    }

    if (req.url.empty()) {
        Console::Warn("http_request: empty URL");
        Luau::PushNil(L);
        return 1;
    }

    auto resp = HTTP::Send(req);

    api.createtable(L, 0, 5);

    Luau::PushString(L, "StatusCode");
    Luau::PushNumber(L, resp.status);
    api.rawset(L, -3);

    Luau::PushString(L, "Body");
    Luau::PushString(L, resp.body);
    api.rawset(L, -3);

    Luau::PushString(L, "Success");
    Luau::PushBool(L, resp.error.empty());
    api.rawset(L, -3);

    Luau::PushString(L, "ErrorMessage");
    Luau::PushString(L, resp.error);
    api.rawset(L, -3);

    return 1;
}

int Print(lua_State* L, bool warn) {
    auto& api = Luau::Get();
    if (!api.gettop || !api.tolstring) return 0;

    int n = api.gettop(L);
    std::string msg;
    for (int i = 1; i <= n; ++i) {
        if (i > 1) msg += "\t";
        size_t len = 0;
        const char* s = api.tolstring(L, i, &len);
        if (s) msg.append(s, len);
        else msg += "?";
    }
    if (warn) Console::Warn(msg);
    else      Console::Info(msg);
    return 0;
}

void RegisterCFunction(lua_State* L, const char* name, int (*fn)(lua_State*)) {
    auto& api = Luau::Get();
    if (!api.pushcclosure || !api.setglobal) return;

    api.pushcclosure(L, reinterpret_cast<void*>(fn), 0);
    api.setglobal(L, name);
}

}  // namespace ClosureUtils

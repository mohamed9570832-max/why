#pragma once

#include <cstdint>
#include <string>

#include "unc/lua.hpp"

namespace ClosureUtils {

int PushNil(lua_State* L);
int PushBool(lua_State* L, bool b);
int PushNumber(lua_State* L, double n);
int PushString(lua_State* L, const char* s);

int PushGlobalEnv(lua_State* L);
int PushRegistry(lua_State* L);
int PushGC(lua_State* L);

int NewCClosure(lua_State* L);
int IsCClosure(lua_State* L);
int IsLClosure(lua_State* L);
int HookFunction(lua_State* L);
int GetRawMetatable(lua_State* L);
int SetRawMetatable(lua_State* L);
int HookMetamethod(lua_State* L);

int GetNameCallMethod(lua_State* L);
int SetNameCallMethod(lua_State* L);

int LoadString(lua_State* L);
int Require(lua_State* L);
int GetFenv(lua_State* L);
int SetFenv(lua_State* L);
int GetScriptEnv(lua_State* L);

void ExecuteChunk(lua_State* L, const std::string& source, const std::string& chunkname);

int GetInstances(lua_State* L);
int GetNilInstances(lua_State* L);
int GetConnections(lua_State* L);
int FireSignal(lua_State* L);
int GetHui(lua_State* L);
int CloneRef(lua_State* L);

int ReadFile(lua_State* L);
int WriteFile(lua_State* L);
int AppendFile(lua_State* L);
int IsFile(lua_State* L);
int DelFile(lua_State* L);
int ListFiles(lua_State* L);
int MakeFolder(lua_State* L);
int DelFolder(lua_State* L);

int HttpRequest(lua_State* L);

int Print(lua_State* L, bool warn);

void RegisterCFunction(lua_State* L, const char* name, int (*fn)(lua_State*));

}  // namespace ClosureUtils

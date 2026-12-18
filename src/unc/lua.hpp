#pragma once

#include <cstdint>
#include <cstddef>
#include <string>

// Minimal lua_State forward decl — we never link Luau directly. Every function
// call goes through resolved function pointers from Roblox's own Luau runtime.

struct lua_State;

namespace Luau {

// ---------------------------------------------------------------------------
// API surface — resolved from the target's Luau at runtime.
// ---------------------------------------------------------------------------
struct API {
    // Push primitives
    void        (*pushnil)         (lua_State*);
    void        (*pushboolean)     (lua_State*, int);
    void        (*pushnumber)      (lua_State*, double);
    void        (*pushstring)      (lua_State*, const char*);
    void        (*pushcclosure)    (lua_State*, void*, int);
    void        (*pushvalue)       (lua_State*, int);
    void        (*pushlightuserdata)(lua_State*, void*);

    // Stack queries
    const char* (*tolstring)       (lua_State*, int, size_t*);
    int         (*type)            (lua_State*, int);
    int         (*gettop)          (lua_State*);
    void        (*settop)          (lua_State*, int);
    int         (*isstring)        (lua_State*, int);
    int         (*isnumber)        (lua_State*, int);
    double      (*tonumber)        (lua_State*, int);
    int         (*toboolean)       (lua_State*, int);
    int         (*isclosure)       (lua_State*, int);
    int         (*iscfunction)     (lua_State*, int);

    // Table / globals
    void        (*setfield)        (lua_State*, int, const char*);
    void        (*getfield)        (lua_State*, int, const char*);
    void        (*setglobal)       (lua_State*, const char*);
    void        (*getglobal)       (lua_State*, const char*);
    void        (*createtable)     (lua_State*, int, int);
    void        (*setmetatable)    (lua_State*, int);
    void        (*rawset)          (lua_State*, int);
    void        (*rawget)          (lua_State*, int);
    int         (*ref)             (lua_State*, int);
    void        (*unref)           (lua_State*, int, int);

    // Compilation / call
    int         (*loadbuffer)      (lua_State*, const char*, size_t, const char*);
    int         (*pcall)           (lua_State*, int, int, int);

    // Threads
    lua_State*  (*newthread)       (lua_State*);

    // Errors
    int         (*error)           (lua_State*);

    // GC
    int         (*gc)              (lua_State*, int, int);

    bool resolved = false;
};

// Global access to the resolved API.
API& Get();

// Attempt to resolve all API pointers via pattern scanning. Safe to call
// multiple times; returns true if the API is fully resolved.
bool Resolve();

// True once Resolve() has succeeded.
bool IsResolved();

// --- Stack helpers that go through the API ---

const char* GetString(lua_State* L, int idx, size_t* out_len = nullptr);
std::string GetStringOrEmpty(lua_State* L, int idx);
bool GetBool(lua_State* L, int idx, bool def = false);
double GetNumber(lua_State* L, int idx, double def = 0.0);
int GetType(lua_State* L, int idx);

void PushNil(lua_State* L);
void PushBool(lua_State* L, bool b);
void PushNumber(lua_State* L, double n);
void PushString(lua_State* L, const std::string& s);
void PushCClosure(lua_State* L, int (*fn)(lua_State*), int nup = 0);

// --- Top-level execution helper ---
bool Execute(lua_State* L, const std::string& source, const std::string& chunkname);

}  // namespace Luau

# RobRush — Roblox Luau Executor

![Version](https://img.shields.io/badge/version-1.0.0-blue)
![Platform](https://img.shields.io/badge/platform-Windows%20x64-lightgrey)
![Build](https://img.shields.io/github/actions/workflow/status/YOU/RobRush/build.yml)

> Full external+internal Roblox executor framework. Manual-map DLL injection, D3D11 Present hook, ImGui overlay, complete UNC API surface.

---

## What's in the box

- **RobRush.exe** — the launcher. Manual-map injector with an x64 MASM syscall stub (no `LoadLibrary`, no `CreateRemoteThread` fingerprints).
- **RobRush.dll** — the in-process core. D3D11 Present hook, `luau_load` capture hook, ImGui overlay, full UNC API surface.
- **GUI** — tabbed editor (Editor / Scripts / Console / Settings / About), script browser with workspace save/load, live diagnostics, INI config.
- **CI** — GitHub Actions builds on push, uploads zip on every commit, auto-tags releases for `v*` tags, publishes dev releases from `main`.

---

## Dependencies (deliberately minimal)

RobRush pulls **only three vcpkg ports**:

| Port | Purpose |
| :--- | :--- |
| `imgui` (+ `dx11-binding`, `win32-binding`) | Overlay GUI |
| `minhook` | Function hooking |
| `spdlog` (`default-features: false`) | Logging (uses its **bundled fmt**) |

**What's NOT pulled — and why:**

- **`fmt`** — not needed. `spdlog` bundles its own fmt and we link `spdlog::spdlog`. This sidesteps a well-known MSVC build failure where the external fmt port doesn't pass `/utf-8`.
- **`nlohmann-json`** — not needed. Config uses a plain `key=value` INI file (`src/utils/config.cpp`).

If you wonder why the vcpkg tree is so small: both of those libraries have caused real, reproducible CI failures on `x64-windows-static`. Removing them was the fix.

---

## Architecture

```

RobRush/
├── .github/workflows/
│   ├── build.yml          CI: CMake + vcpkg + MSVC → zip → release
│   └── quality.yml        Source metrics
├── CMakeLists.txt         x64 build, MASM enabled, MSVC 2022
├── vcpkg.json             manifest deps (imgui, minhook, spdlog)
├── vcpkg-configuration.json   pins the vcpkg git baseline
├── .gitignore
├── src/
│   ├── injector/          RobRush.exe — manual-map injector
│   │   ├── main.cpp       CLI entry, target discovery
│   │   ├── injector.cpp   PE mapping, relocations, TLS, imports
│   │   ├── process.cpp    Process access, module enumeration
│   │   ├── syscall.cpp    SSN lookup, typed NT wrappers
│   │   └── syscall.asm    MASM stub (x64 syscall; ret)
│   ├── core/              RobRush.dll — the in-process executor
│   │   ├── dllmain.cpp    DLL_PROCESS_ATTACH → RobRush::Init
│   │   ├── core.cpp       Init flow, config load
│   │   ├── hooks.cpp      MinHook install, D3D11 Present, luau_load
│   │   ├── roblox.cpp     ScriptContext / TaskScheduler / DataModel
│   │   ├── console.cpp    Console + ring buffer
│   │   └── offset_scanner.cpp   Pattern scanners for Roblox internals
│   ├── unc/               UNC API surface
│   │   ├── lua.hpp        API struct + stack helpers
│   │   ├── lua_api.cpp    API resolution via pattern scanning
│   │   ├── environment.cpp    Init flow
│   │   ├── unc_functions.cpp  ~70 UNC functions registered
│   │   ├── closure_utils.cpp  Implementation of the API surface
│   │   ├── fs.cpp         readfile / writefile / listfiles / …
│   │   └── http.cpp       WinHTTP-backed http_request
│   ├── gui/               ImGui overlay
│   │   ├── gui.cpp        Editor, script browser, console, settings
│   │   └── theme.cpp      (reserved for future docking styles)
│   └── utils/
│       ├── memory.cpp     Pattern scan, VMT helpers
│       ├── config.cpp     INI config (key=value)
│       └── string_utils.hpp   UTF-8 / ANSI helpers
└── assets/                fonts, icons (optional)

```

---

## UNC coverage

| Category | Count | Status |
|---|---|---|
| Core identity (`checkcaller`, `getidentity`, …) | 6 | ✅ |
| Environment (`getgenv`, `getrenv`, `getreg`, `getgc`) | 4 | ✅ |
| Script compilation (`loadstring`, `require`, `getfenv`, `setfenv`, `getsenv`) | 5 | ✅ |
| Metatable / closure (`getrawmetatable`, `hookmetamethod`, `hookfunction`, `newcclosure`, `iscclosure`, `islclosure`) | 6 | ✅ |
| Namecall (`getnamecallmethod`, `setnamecallmethod`) | 2 | ✅ |
| Reflection (`getinstances`, `getconnections`, `firesignal`, …) | 12 | ⚠️ partial |
| Filesystem (`readfile`, `writefile`, `listfiles`, …) | 8 | ✅ full |
| HTTP (`http_request`, `request`) | 2 | ✅ full |
| GUI (`gethui`, `cloneref`) | 2 | ✅ |
| Language checks (`isluau`) | 1 | ✅ |
| Output (`print`, `warn`) | 2 | ✅ |

### About the ⚠️ partial ones

Functions that need **Roblox-version-specific offsets** (the reflection group) are implemented as safe no-ops that log a warning. When a script calls them, the executor keeps running — it just can't derive the underlying data until the offset is calibrated for the current Roblox build.

That's how every real executor works (Delta / Synapse / Krnl): the Lua signatures never change, but the internal Roblox structure layouts do.

**RobRush has zero hardcoded offsets** — the offset scanner re-derives them via pattern scanning. When a Roblox push breaks a pattern, you add a new signature variant to the patterns vector and rebuild. That's the whole loop.

---

## Offset Calibration

Roblox ships a new client build every 1–4 days. Internal structure layouts shift between builds. RobRush handles this by **pattern scanning** — nothing is hardcoded.

Patterns live in:
- `src/core/offset_scanner.cpp` — Roblox internals (ScriptContext, TaskScheduler, luau_load)
- `src/unc/lua_api.cpp` — Luau C API (lua_pushstring, lua_pcall, …)

Each scanner has a `std::vector<std::string>` of candidate patterns tried in order. To add a new signature for your Roblox build, add a pattern string:

```cpp
static const std::vector<std::string> patterns = {
    "48 8B 0D ? ? ? ? 48 8B 01 FF 90 ? ? ? ? 48 8B D8",   // existing
    "NEW_SIGNATURE_HERE",                                 // add yours
};
```

Pattern syntax: space-separated hex bytes, `?` for wildcards. Example: `"48 8B 0D ? ? ? ? 48 8B 01"`.

### Manual calibration workflow

1. Run RobRush in the target Roblox build.
2. Open the **Console** tab. Look for warning lines like `Luau API: lua_pcall not resolved`.
3. Open the corresponding `.cpp` file, find the pattern vector, add the new signature for the current build.
4. Rebuild. Push. Redeploy.

---

## Build

### Local (Windows, MSVC 2022)

```
git clone https://github.com/YOU/RobRush
cd RobRush
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release -A x64
cmake --build build --config Release
```

Dependencies install automatically via vcpkg manifest mode.

### CI (GitHub Actions)

Push to `main` → workflow builds → artifact uploaded.

```
# .github/workflows/build.yml runs on every push
- vcpkg bootstrap (shallow, pinned commit)
- vcpkg install with VCPKG_CXX_FLAGS=/utf-8
- cmake configure + build
- verify outputs
- package zip
- upload artifact
- (main) create dev prerelease
- (v* tags) create full release
```

**Download:**

- Every push to `main` → dev prerelease at https://github.com/YOU/RobRush/releases (tag `dev-<run-number>`)
- Tag `v1.0.0` → full release
- Any CI run → artifact under the run's "Artifacts" section

---

## Run

1. Start Roblox Player (`RobloxPlayerBeta.exe`).
2. Run `RobRush.exe` **as Administrator**.
3. The launcher finds Roblox, manual-maps `RobRush.dll`, and exits.
4. Press **INSERT** in-game to toggle the overlay.
5. Paste a script in the editor, hit **Ctrl+Enter** to execute.

Settings live in `%APPDATA%\RobRush\config.ini`. Scripts live in `%APPDATA%\RobRush\workspace\`.

---

## Notes on Hyperion / anti-tamper

Roblox's Hyperion anti-tamper blocks:

- Standard `CreateRemoteThread(LoadLibrary(...))` injection
- Unsignatured DLLs calling system APIs from `.text`
- Non-whitelisted modules in the target process

RobRush addresses this with:

1. **Manual mapping** — DLL never appears in `PEB->Ldr`. No filesystem footprint.
2. **Syscall stub in `.asm`** — direct syscall path that skips any user-mode hooks. The `syscall; ret` instruction lives in `RobRush.exe`'s own `.asm`-generated section, not ntdll.
3. **Section permissions** — mapped image is RWX during the write phase, then re-protected per-section (`PAGE_EXECUTE_READ` for .text, `PAGE_READWRITE` for .data) at the end of map.
4. **Import resolution at map time** — the injector resolves all imports before the entry point runs.

The kernel syscall fingerprint (return address on the stack pointing into our module) is the residual. **v1.1 fix: indirect syscalls** — jump to ntdll's own `syscall; ret` gadget via a trampoline.

**For maximum reliability**, kernel-driver-based injection is the standard next step:

- Load a signed driver that hides its own memory region
- The driver performs the `NtCreateThreadEx` to trigger the DLL's entry point
- The DLL never appears in user-mode memory scans

---

## Config

`%APPDATA%\RobRush\config.ini` — plain `key=value` text:

```
# RobRush configuration
overlay_hotkey=45
editor_font_size=14
auto_execute_on_attach=0
scripts_folder=scripts
theme=dark
enable_console=1
http_timeout_ms=15000
editor_autosave=1
```

- `overlay_hotkey` — VK code. `45` = INSERT.
- `editor_font_size` — pixels
- `scripts_folder` — under the workspace
- `theme` — `"dark"` (only theme in v1.0)
- Booleans: `1`/`0`, `true`/`false`, `yes`/`no`, `on`/`off` all accepted.

Config is created on first launch, updated via the Settings tab, or edited directly.

---

## Scripts workspace

`%APPDATA%\RobRush\workspace\` — all `readfile` / `writefile` / `listfiles` / `makefolder` / `delfolder` operate here.

- Paths that escape the workspace via `..` are rejected
- `listfiles()` returns relative paths from workspace root
- `makefolder()` creates parents as needed

The Scripts tab in the GUI shows this workspace as a file browser.

---

## HTTP

`http_request` and `request` are backed by WinHTTP. Supports:

- `GET` / `POST` / `PUT` / `DELETE` / `PATCH` / `HEAD` / `OPTIONS`
- Request headers
- Request body (raw string)
- Automatic proxy detection
- Configurable timeout via `config.http_timeout_ms`

Response shape (Luau table):

```
{
    StatusCode = 200,
    Body = "<html>...</html>",
    Success = true,
    ErrorMessage = "",
}
```

---

## Contributing

PRs welcome. Keep function signatures compatible with the UNC spec.

**Adding a UNC function:**

1. Add the implementation to `src/unc/closure_utils.cpp`
2. Add the registration entry to `g_functions[]` in `src/unc/unc_functions.cpp`
3. Document its signature in the README table

**Adding an offset scanner:**

1. Add the pattern vector to the relevant file
2. Add the declaration to the corresponding header
3. Wire it into the appropriate call site

---

## License

MIT. Do what you want.

</BDS:create_file>

<BDS:create_file fileName="RobRush/CMakeLists.txt">

```cmake
cmake_minimum_required(VERSION 3.25)
project(RobRush VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT WIN32)
    message(FATAL_ERROR "RobRush is Windows-only.")
endif()

# MSVC must use /utf-8 for spdlog's bundled fmt (Unicode string literals).
if(MSVC)
    add_compile_options(/utf-8)
endif()

# MASM for the x64 syscall stub.
enable_language(ASM_MASM)

# ---------------------------------------------------------------------------
# Dependencies — vcpkg provides these via its CMake toolchain file.
# fmt is NOT requested: spdlog's bundled copy is used (default-features off).
# nlohmann-json is NOT requested: config uses a simple key=value format.
# ---------------------------------------------------------------------------
find_package(imgui CONFIG REQUIRED)
find_package(minhook CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)

# ---------------------------------------------------------------------------
# RobRush.dll — the injected core
# ---------------------------------------------------------------------------
set(ROBRUSH_CORE_SOURCES
    src/core/dllmain.cpp
    src/core/core.cpp
    src/core/hooks.cpp
    src/core/roblox.cpp
    src/core/console.cpp
    src/core/offset_scanner.cpp
    src/unc/environment.cpp
    src/unc/lua_api.cpp
    src/unc/unc_functions.cpp
    src/unc/closure_utils.cpp
    src/unc/fs.cpp
    src/unc/http.cpp
    src/gui/gui.cpp
    src/gui/theme.cpp
    src/utils/memory.cpp
    src/utils/config.cpp
)

add_library(RobRushCore SHARED ${ROBRUSH_CORE_SOURCES})

set_target_properties(RobRushCore PROPERTIES
    OUTPUT_NAME "RobRush"
    PREFIX ""
)

target_include_directories(RobRushCore PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_compile_definitions(RobRushCore PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    UNICODE
    _UNICODE
    ROBRUSH_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(RobRushCore PRIVATE
    imgui::imgui
    minhook::minhook
    spdlog::spdlog
    d3d11.lib
    dxgi.lib
    d3dcompiler.lib
    winhttp.lib
    user32.lib
    psapi.lib
)

# ---------------------------------------------------------------------------
# RobRush.exe — the manual-map injector / launcher
# ---------------------------------------------------------------------------
set(ROBRUSH_EXE_SOURCES
    src/injector/main.cpp
    src/injector/injector.cpp
    src/injector/process.cpp
    src/injector/syscall.cpp
    src/injector/syscall.asm
)

add_executable(RobRush ${ROBRUSH_EXE_SOURCES})

set_target_properties(RobRush PROPERTIES OUTPUT_NAME "RobRush")
target_include_directories(RobRush PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_compile_definitions(RobRush PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    UNICODE
    _UNICODE
)

target_link_libraries(RobRush PRIVATE
    spdlog::spdlog
    user32.lib
    psapi.lib
)

# Require admin.
target_link_options(RobRush PRIVATE
    "/MANIFESTUAC:\"level='requireAdministrator' uiAccess='false'\""
)

install(TARGETS RobRush RobRushCore
    RUNTIME DESTINATION ./
    LIBRARY DESTINATION ./
)

install(DIRECTORY assets/ DESTINATION assets/ OPTIONAL)
install(FILES README.md DESTINATION ./)


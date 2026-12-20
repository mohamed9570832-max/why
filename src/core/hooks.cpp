#include "core/hooks.hpp"
#include "core/console.hpp"
#include "core/offset_scanner.hpp"
#include "core/roblox.hpp"
#include "gui/gui.hpp"
#include "unc/environment.hpp"

#include <MinHook.h>

#include <atomic>
#include <cstdio>
#include <mutex>

#include <d3d11.h>
#include <dxgi.h>
#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
    HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace {

using PresentFn = HRESULT(WINAPI*)(IDXGISwapChain*, UINT, UINT);
using ResizeBuffersFn = HRESULT(WINAPI*)(IDXGISwapChain*, UINT, UINT, UINT,
                                         DXGI_FORMAT, UINT);

PresentFn g_orig_present = nullptr;
ResizeBuffersFn g_orig_resize = nullptr;
WNDPROC g_orig_wndproc = nullptr;

ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_context = nullptr;
IDXGISwapChain* g_swapchain = nullptr;
HWND g_window = nullptr;

bool g_imgui_ready = false;
bool g_wndproc_hooked = false;
std::atomic<bool> g_overlay_visible{true};

using LuauLoadFn = int(__fastcall*)(void*, const char*, const char*, size_t, void*);
LuauLoadFn g_orig_luau_load = nullptr;

std::atomic<uintptr_t> g_captured_lua_state{0};
std::mutex g_env_mu;
bool g_env_initialized = false;

bool InitImGui(IDXGISwapChain* swapchain) {
    if (FAILED(swapchain->GetDevice(__uuidof(ID3D11Device), (void**)&g_device))) {
        Console::Error("GetDevice failed");
        return false;
    }
    g_device->GetImmediateContext(&g_context);

    DXGI_SWAP_CHAIN_DESC desc{};
    swapchain->GetDesc(&desc);
    g_window = desc.OutputWindow;
    g_swapchain = swapchain;

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;

    ImGui_ImplWin32_Init(g_window);
    ImGui_ImplDX11_Init(g_device, g_context);

    GUI::ApplyTheme();
    GUI::LoadFonts();

    g_imgui_ready = true;
    Console::Info("ImGui initialized");
    return true;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_KEYDOWN && wParam == VK_INSERT) {
        Hooks::ToggleOverlay();
    }
    if (g_imgui_ready && g_overlay_visible.load()) {
        if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam)) {
            return true;
        }
    }
    return CallWindowProcW(g_orig_wndproc, hwnd, msg, wParam, lParam);
}

HRESULT WINAPI PresentHook(IDXGISwapChain* swapchain, UINT sync, UINT flags) {
    if (!g_imgui_ready) {
        InitImGui(swapchain);
        if (g_imgui_ready && !g_wndproc_hooked && g_window) {
            g_orig_wndproc = reinterpret_cast<WNDPROC>(
                SetWindowLongPtrW(g_window, GWLP_WNDPROC,
                                  reinterpret_cast<LONG_PTR>(WndProc)));
            g_wndproc_hooked = true;
            Console::Info("WndProc hooked");
        }
    }

    if (g_imgui_ready) {
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        if (g_overlay_visible.load()) GUI::Render();
        ImGui::Render();
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }

    return g_orig_present(swapchain, sync, flags);
}

HRESULT WINAPI ResizeBuffersHook(IDXGISwapChain* swapchain, UINT count, UINT w,
                                 UINT h, DXGI_FORMAT format, UINT flags) {
    if (g_imgui_ready) ImGui_ImplDX11_InvalidateDeviceObjects();
    auto hr = g_orig_resize(swapchain, count, w, h, format, flags);
    if (g_imgui_ready) ImGui_ImplDX11_CreateDeviceObjects();
    return hr;
}

int __fastcall LuauLoadHook(void* lua_state, const char* chunkname,
                            const char* source, size_t size, void* env) {
    int result = g_orig_luau_load(lua_state, chunkname, source, size, env);

    uintptr_t L = reinterpret_cast<uintptr_t>(lua_state);
    if (L && g_captured_lua_state.load() == 0) {
        g_captured_lua_state.store(L);
        std::lock_guard<std::mutex> lock(g_env_mu);
        if (!g_env_initialized) {
            g_env_initialized = true;
            Console::Info("Lua state captured via luau_load");
            Environment::Initialize(L);
        }
    }
    return result;
}

void InstallPresentHook() {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"RobRushDummy";
    RegisterClassExW(&wc);

    HWND dummy = CreateWindowW(wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW,
                               0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);

    DXGI_SWAP_CHAIN_DESC desc{};
    desc.BufferCount = 1;
    desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.OutputWindow = dummy;
    desc.SampleDesc.Count = 1;
    desc.Windowed = TRUE;
    desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    ID3D11Device* dev = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    IDXGISwapChain* sc = nullptr;
    D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, &level, 1,
        D3D11_SDK_VERSION, &desc, &sc, &dev, nullptr, &ctx);
    if (FAILED(hr)) {
        Console::Error("D3D11 dummy init failed");
        return;
    }

    auto* vtable = *reinterpret_cast<void***>(sc);
    void* present_addr = vtable[8];
    void* resize_addr = vtable[13];

    Console::Info("Installing Present hook...");
    MH_STATUS st1 = MH_CreateHook(present_addr, &PresentHook,
                                  reinterpret_cast<LPVOID*>(&g_orig_present));
    Console::Info("  MH_CreateHook(Present) = " + std::to_string(static_cast<int>(st1)));

    MH_STATUS st2 = MH_CreateHook(resize_addr, &ResizeBuffersHook,
                                  reinterpret_cast<LPVOID*>(&g_orig_resize));
    Console::Info("  MH_CreateHook(ResizeBuffers) = " + std::to_string(static_cast<int>(st2)));

    MH_STATUS en1 = MH_EnableHook(present_addr);
    Console::Info("  MH_EnableHook(Present) = " + std::to_string(static_cast<int>(en1)));

    MH_STATUS en2 = MH_EnableHook(resize_addr);
    Console::Info("  MH_EnableHook(ResizeBuffers) = " + std::to_string(static_cast<int>(en2)));

    if (st1 != MH_OK || en1 != MH_OK) {
        Console::Error("Present hook FAILED — overlay will not show");
    } else {
        Console::Info("Present hook installed OK");
    }

    dev->Release();
    ctx->Release();
    sc->Release();
    DestroyWindow(dummy);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
}

void InstallLuauHook() {
    auto addr = OffsetScanner::LuauLoadAddress();
    if (!addr) {
        Console::Warn("luau_load not found (offset scan failed)");
        return;
    }
    Console::Info("luau_load found: hooking");
    MH_STATUS st = MH_CreateHook(reinterpret_cast<LPVOID>(addr), &LuauLoadHook,
                                 reinterpret_cast<LPVOID*>(&g_orig_luau_load));
    Console::Info("  MH_CreateHook(luau_load) = " + std::to_string(static_cast<int>(st)));
    MH_STATUS en = MH_EnableHook(reinterpret_cast<LPVOID>(addr));
    Console::Info("  MH_EnableHook(luau_load) = " + std::to_string(static_cast<int>(en)));
}

}  // namespace

namespace Hooks {

bool InstallAll() {
    if (MH_Initialize() != MH_OK) {
        Console::Error("MinHook initialize failed");
        return false;
    }
    InstallPresentHook();
    InstallLuauHook();
    Console::Info("All hooks installed");
    return true;
}

void RemoveAll() {
    MH_DisableHook(MH_ALL_HOOKS);
    MH_Uninitialize();
    if (g_imgui_ready) {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        g_imgui_ready = false;
    }
    if (g_wndproc_hooked && g_window && g_orig_wndproc) {
        SetWindowLongPtrW(g_window, GWLP_WNDPROC,
                          reinterpret_cast<LONG_PTR>(g_orig_wndproc));
        g_wndproc_hooked = false;
    }
}

void ToggleOverlay() { g_overlay_visible.store(!g_overlay_visible.load()); }
bool IsOverlayVisible() { return g_overlay_visible.load(); }
uintptr_t CapturedLuaState() { return g_captured_lua_state.load(); }

}  // namespace Hooks

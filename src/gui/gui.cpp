#include "gui/gui.hpp"
#include "core/console.hpp"
#include "core/hooks.hpp"
#include "core/offset_scanner.hpp"
#include "unc/environment.hpp"
#include "unc/fs.hpp"
#include "unc/lua.hpp"
#include "utils/config.hpp"

#include <imgui.h>
#include <imgui_stdlib.h>

#include <filesystem>
#include <string>
#include <vector>

namespace GUI {

namespace {

std::string g_editor_buffer;
char g_script_name[128] = "example.lua";
std::vector<std::string> g_script_list;
bool g_scan_needed = true;
char g_new_script_name[128] = "";

enum Tab {
    TAB_EDITOR = 0,
    TAB_SCRIPTS,
    TAB_CONSOLE,
    TAB_SETTINGS,
    TAB_ABOUT,
};

void RefreshScriptList() {
    g_script_list = FS::List("");
    g_scan_needed = false;
}

}  // namespace

void ApplyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 6.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 3.0f;
    style.ScrollbarRounding = 4.0f;
    style.WindowBorderSize = 1.0f;
    style.TabRounding = 4.0f;

    ImVec4* c = style.Colors;
    c[ImGuiCol_WindowBg]          = ImVec4(0.09f, 0.09f, 0.11f, 0.96f);
    c[ImGuiCol_ChildBg]           = ImVec4(0.11f, 0.11f, 0.13f, 0.96f);
    c[ImGuiCol_PopupBg]           = ImVec4(0.11f, 0.11f, 0.13f, 0.98f);
    c[ImGuiCol_Border]            = ImVec4(0.22f, 0.22f, 0.26f, 1.00f);
    c[ImGuiCol_FrameBg]           = ImVec4(0.14f, 0.14f, 0.17f, 1.00f);
    c[ImGuiCol_FrameBgHovered]    = ImVec4(0.20f, 0.20f, 0.25f, 1.00f);
    c[ImGuiCol_FrameBgActive]     = ImVec4(0.26f, 0.26f, 0.33f, 1.00f);
    c[ImGuiCol_TitleBg]           = ImVec4(0.08f, 0.08f, 0.10f, 1.00f);
    c[ImGuiCol_TitleBgActive]     = ImVec4(0.12f, 0.12f, 0.15f, 1.00f);
    c[ImGuiCol_Button]            = ImVec4(0.28f, 0.42f, 0.85f, 1.00f);
    c[ImGuiCol_ButtonHovered]     = ImVec4(0.35f, 0.50f, 0.95f, 1.00f);
    c[ImGuiCol_ButtonActive]      = ImVec4(0.24f, 0.36f, 0.75f, 1.00f);
    c[ImGuiCol_Header]            = ImVec4(0.24f, 0.24f, 0.30f, 1.00f);
    c[ImGuiCol_HeaderHovered]     = ImVec4(0.32f, 0.32f, 0.40f, 1.00f);
    c[ImGuiCol_HeaderActive]      = ImVec4(0.40f, 0.40f, 0.50f, 1.00f);
    c[ImGuiCol_Text]              = ImVec4(0.92f, 0.92f, 0.95f, 1.00f);
    c[ImGuiCol_TextDisabled]      = ImVec4(0.55f, 0.55f, 0.60f, 1.00f);
    c[ImGuiCol_Separator]         = ImVec4(0.22f, 0.22f, 0.26f, 1.00f);
    c[ImGuiCol_Tab]               = ImVec4(0.14f, 0.14f, 0.17f, 1.00f);
    c[ImGuiCol_TabHovered]        = ImVec4(0.26f, 0.40f, 0.80f, 1.00f);

    // Tab active color — name changed across imgui versions.
#if defined(IMGUI_VERSION_NUM) && IMGUI_VERSION_NUM >= 19000
    c[ImGuiCol_TabSelected]       = ImVec4(0.24f, 0.36f, 0.72f, 1.00f);
#else
    c[ImGuiCol_TabActive]         = ImVec4(0.24f, 0.36f, 0.72f, 1.00f);
#endif
}

void LoadFonts() {
    ImGuiIO& io = ImGui::GetIO();
    auto& cfg = Config::Get();

    io.Fonts->AddFontDefault();

    const char* paths[] = {
        "C:\\Windows\\Fonts\\segoeui.ttf",
        "C:\\Windows\\Fonts\\consola.ttf",
    };
    for (auto* p : paths) {
        if (std::filesystem::exists(p)) {
            io.Fonts->AddFontFromFileTTF(p, static_cast<float>(cfg.editor_font_size));
            break;
        }
    }
}

static void RenderEditorTab() {
    auto L = Hooks::CapturedLuaState();

    ImGui::TextUnformatted("File:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(220);
    ImGui::InputText("##name", g_script_name, sizeof(g_script_name));

    ImGui::SameLine();
    if (ImGui::Button("Execute")) {
        if (L) Environment::ExecuteString(g_editor_buffer, g_script_name);
        else   Console::Warn("Cannot execute: no Lua state captured");
    }

    ImGui::SameLine();
    if (ImGui::Button("Save")) {
        FS::Write(g_script_name, g_editor_buffer);
        Console::Info(std::string("Saved ") + g_script_name);
        g_scan_needed = true;
    }

    ImGui::SameLine();
    if (ImGui::Button("Clear")) g_editor_buffer.clear();

    ImGui::Separator();

    ImGui::InputTextMultiline(
        "##script_editor",
        &g_editor_buffer,
        ImVec2(-1, -1),
        ImGuiInputTextFlags_AllowTabInput
    );

    if (ImGui::IsItemFocused() &&
        ImGui::IsKeyPressed(ImGuiKey_Enter, false) &&
        ImGui::GetIO().KeyCtrl) {
        if (L) Environment::ExecuteString(g_editor_buffer, g_script_name);
    }
}

static void RenderScriptsTab() {
    if (g_scan_needed) RefreshScriptList();

    if (ImGui::Button("Refresh")) g_scan_needed = true;
    ImGui::SameLine();
    ImGui::SetNextItemWidth(180);
    ImGui::InputText("##new_script", g_new_script_name, sizeof(g_new_script_name));
    ImGui::SameLine();
    if (ImGui::Button("New") && g_new_script_name[0]) {
        std::string path = g_new_script_name;
        if (path.find(".lua") == std::string::npos) path += ".lua";
        FS::Write(path, "-- new script\n");
        g_scan_needed = true;
        g_new_script_name[0] = 0;
    }

    ImGui::Separator();

    ImGui::BeginChild("##script_list", ImVec2(0, 0), true);
    for (const auto& name : g_script_list) {
        if (ImGui::Selectable(name.c_str())) {
            auto content = FS::Read(name);
            if (content) {
                g_editor_buffer = *content;
                strncpy_s(g_script_name, sizeof(g_script_name), name.c_str(), _TRUNCATE);
            }
        }
        if (ImGui::BeginPopupContextItem()) {
            if (ImGui::MenuItem("Delete")) {
                FS::Delete(name);
                g_scan_needed = true;
            }
            ImGui::EndPopup();
        }
    }
    ImGui::EndChild();
}

static void RenderConsoleTab() {
    auto log = Console::Snapshot();
    ImGui::BeginChild("##console", ImVec2(0, 0), true,
                      ImGuiWindowFlags_HorizontalScrollbar);
    ImGui::TextUnformatted(log.c_str());
    ImGui::EndChild();
}

static void RenderSettingsTab() {
    auto& cfg = Config::Get();

    ImGui::TextUnformatted("Settings");
    ImGui::Separator();
    ImGui::Checkbox("Enable console logging", &cfg.enable_console);
    ImGui::Checkbox("Auto-execute on attach", &cfg.auto_execute_on_attach);
    ImGui::Checkbox("Editor autosave", &cfg.editor_autosave);
    ImGui::SliderInt("Editor font", &cfg.editor_font_size, 10, 24);
    ImGui::SliderInt("HTTP timeout (ms)", &cfg.http_timeout_ms, 1000, 60000);

    ImGui::Separator();
    if (ImGui::Button("Save settings")) {
        Config::Save();
        Console::Info("Config saved");
    }
    ImGui::SameLine();
    if (ImGui::Button("Rescan offsets")) {
        OffsetScanner::Invalidate();
        Console::Info("Offset cache invalidated");
    }

    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.55f, 0.55f, 0.60f, 1.0f),
        "Workspace: %s", FS::Workspace().string().c_str());
    ImGui::TextColored(ImVec4(0.55f, 0.55f, 0.60f, 1.0f),
        "Config: %%APPDATA%%\\RobRush\\config.ini");
}

static void RenderAboutTab() {
    ImGui::Text("RobRush — Roblox Luau Executor");
    ImGui::Text("Version 1.0.0");
    ImGui::Separator();

    auto L = Hooks::CapturedLuaState();
    ImGui::TextUnformatted("Lua state:"); ImGui::SameLine();
    if (L) ImGui::TextColored(ImVec4(0.35f, 0.75f, 0.45f, 1.0f), "0x%p", (void*)L);
    else   ImGui::TextColored(ImVec4(0.85f, 0.55f, 0.35f, 1.0f), "not attached");

    ImGui::TextUnformatted("Luau API:"); ImGui::SameLine();
    if (Luau::IsResolved()) {
        ImGui::TextColored(ImVec4(0.35f, 0.75f, 0.45f, 1.0f), "resolved");
    } else {
        ImGui::TextColored(ImVec4(0.85f, 0.55f, 0.35f, 1.0f), "unresolved");
    }

    ImGui::Separator();
    ImGui::TextWrapped(
        "RobRush is an executor framework: manual-map injector, D3D11 ImGui "
        "overlay, full UNC API surface. See README for calibration."
    );
}

void Render() {
    ImGui::SetNextWindowSize(ImVec2(1100, 720), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(40, 40), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("RobRush", nullptr, ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        return;
    }

    auto L = Hooks::CapturedLuaState();
    if (L) {
        ImGui::TextColored(ImVec4(0.35f, 0.75f, 0.45f, 1.0f),
                           "attached  (Lua 0x%p)", (void*)L);
    } else {
        ImGui::TextColored(ImVec4(0.85f, 0.55f, 0.35f, 1.0f),
                           "waiting for a Lua state...");
    }
    ImGui::SameLine();
    ImGui::Text("  |  hotkey: INSERT");

    ImGui::Separator();

    if (ImGui::BeginTabBar("##main_tabs")) {
        if (ImGui::BeginTabItem("Editor"))   { RenderEditorTab();   ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Scripts"))  { RenderScriptsTab();  ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Console"))  { RenderConsoleTab();  ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Settings")) { RenderSettingsTab(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("About"))    { RenderAboutTab();    ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }

    ImGui::End();
}

void LoadScriptToEditor(const std::string& source) {
    g_editor_buffer = source;
}

}  // namespace GUI

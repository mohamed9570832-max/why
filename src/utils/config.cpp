// Config — simple key=value format, no external JSON dependency.
//
// File: %APPDATA%\RobRush\config.ini
//
// Format:
//   # comment
//   key=value
//   key2=value2
//
// Any line without '=' is ignored. Comments start with '#' or ';'.
// Missing keys use defaults from Settings.

#include "utils/config.hpp"
#include "core/console.hpp"

#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>

namespace Config {

namespace {

Settings g_settings{};
std::mutex g_mu;
bool g_loaded = false;

std::filesystem::path ConfigDir() {
    wchar_t* appdata = nullptr;
    size_t len = 0;
    _wdupenv_s(&appdata, &len, L"APPDATA");
    std::filesystem::path root;
    if (appdata) {
        root = std::filesystem::path(appdata) / "RobRush";
        free(appdata);
    } else {
        root = std::filesystem::temp_directory_path() / "RobRush";
    }
    std::error_code ec;
    std::filesystem::create_directories(root, ec);
    return root;
}

std::filesystem::path ConfigFile() {
    return ConfigDir() / "config.ini";
}

std::string Trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return {};
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

int ParseInt(const std::string& s, int def) {
    try {
        size_t pos = 0;
        int v = std::stoi(s, &pos);
        if (pos == 0) return def;
        return v;
    } catch (...) {
        return def;
    }
}

bool ParseBool(const std::string& s, bool def) {
    std::string l;
    l.reserve(s.size());
    for (char c : s) l.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    if (l == "1" || l == "true" || l == "yes" || l == "on") return true;
    if (l == "0" || l == "false" || l == "no" || l == "off") return false;
    return def;
}

}  // namespace

Settings& Get() { return g_settings; }

Settings& Load() {
    std::lock_guard<std::mutex> lock(g_mu);
    if (g_loaded) return g_settings;

    auto path = ConfigFile();
    if (!std::filesystem::exists(path)) {
        Save();
        g_loaded = true;
        return g_settings;
    }

    try {
        std::ifstream f(path);
        std::string line;
        while (std::getline(f, line)) {
            auto hash = line.find('#');
            if (hash != std::string::npos) line = line.substr(0, hash);
            auto semi = line.find(';');
            if (semi != std::string::npos) line = line.substr(0, semi);

            auto eq = line.find('=');
            if (eq == std::string::npos) continue;

            std::string key = Trim(line.substr(0, eq));
            std::string val = Trim(line.substr(eq + 1));
            if (key.empty()) continue;

            if (key == "overlay_hotkey")
                g_settings.overlay_hotkey = ParseInt(val, g_settings.overlay_hotkey);
            else if (key == "editor_font_size")
                g_settings.editor_font_size = ParseInt(val, g_settings.editor_font_size);
            else if (key == "auto_execute_on_attach")
                g_settings.auto_execute_on_attach = ParseBool(val, g_settings.auto_execute_on_attach);
            else if (key == "scripts_folder")
                g_settings.scripts_folder = val;
            else if (key == "theme")
                g_settings.theme = val;
            else if (key == "enable_console")
                g_settings.enable_console = ParseBool(val, g_settings.enable_console);
            else if (key == "http_timeout_ms")
                g_settings.http_timeout_ms = ParseInt(val, g_settings.http_timeout_ms);
            else if (key == "editor_autosave")
                g_settings.editor_autosave = ParseBool(val, g_settings.editor_autosave);
        }
        Console::Info("Config loaded");
    } catch (const std::exception& e) {
        Console::Warn(std::string("Config parse error: ") + e.what());
    }

    g_loaded = true;
    return g_settings;
}

bool Save() {
    auto path = ConfigFile();
    try {
        std::ofstream f(path, std::ios::trunc);
        if (!f) return false;

        f << "# RobRush configuration\n";
        f << "overlay_hotkey=" << g_settings.overlay_hotkey << "\n";
        f << "editor_font_size=" << g_settings.editor_font_size << "\n";
        f << "auto_execute_on_attach=" << (g_settings.auto_execute_on_attach ? 1 : 0) << "\n";
        f << "scripts_folder=" << g_settings.scripts_folder << "\n";
        f << "theme=" << g_settings.theme << "\n";
        f << "enable_console=" << (g_settings.enable_console ? 1 : 0) << "\n";
        f << "http_timeout_ms=" << g_settings.http_timeout_ms << "\n";
        f << "editor_autosave=" << (g_settings.editor_autosave ? 1 : 0) << "\n";
        return f.good();
    } catch (const std::exception& e) {
        Console::Error(std::string("Config save failed: ") + e.what());
        return false;
    }
}

}  // namespace Config

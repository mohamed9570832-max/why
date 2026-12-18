#pragma once

#include <string>

namespace Config {

struct Settings {
    int overlay_hotkey = 0x2D;
    int editor_font_size = 14;
    bool auto_execute_on_attach = false;
    std::string scripts_folder = "scripts";
    std::string theme = "dark";
    bool enable_console = true;
    int http_timeout_ms = 15000;
    bool editor_autosave = true;
};

Settings& Load();
bool Save();
Settings& Get();

}  // namespace Config

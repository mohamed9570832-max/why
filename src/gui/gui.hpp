#pragma once

#include <string>

namespace GUI {

// Apply the dark theme to the current ImGui context.
void ApplyTheme();

// Load the default font (and optional CJK fallback).
void LoadFonts();

// Per-frame render. Called from the Present hook.
void Render();

// Append a script to the editor.
void LoadScriptToEditor(const std::string& source);

}  // namespace GUI

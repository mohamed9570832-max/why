#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <string>

namespace Console {
void Allocate();
void Log(const std::string& line);
void Info(const std::string& line);
void Warn(const std::string& line);
void Error(const std::string& line);
std::string Snapshot();
}

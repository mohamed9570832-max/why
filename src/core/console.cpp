#include "core/console.hpp"

#include <mutex>
#include <string>

namespace Console {

namespace {
std::mutex g_log_mu;
std::string g_log;
}

void Allocate() {
    if (!AttachConsole(ATTACH_PARENT_PROCESS)) AllocConsole();

    FILE* f = nullptr;
    freopen_s(&f, "CONOUT$", "w", stdout);
    freopen_s(&f, "CONOUT$", "w", stderr);
    freopen_s(&f, "CONIN$",  "r", stdin);

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut) {
        DWORD mode = 0;
        GetConsoleMode(hOut, &mode);
        SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
    SetConsoleTitleW(L"RobRush Core");
}

static void AppendLine(const std::string& tag, const std::string& line) {
    std::string formatted = tag.empty() ? line : (tag + " " + line);
    {
        std::lock_guard<std::mutex> lock(g_log_mu);
        g_log += formatted;
        g_log += '\n';
        if (g_log.size() > 256 * 1024) {
            g_log.erase(0, g_log.size() - 128 * 1024);
        }
    }
    printf("%s\n", formatted.c_str());
    fflush(stdout);
}

void Log(const std::string& line)   { AppendLine("",   line); }
void Info(const std::string& line)  { AppendLine("[+]", line); }
void Warn(const std::string& line)  { AppendLine("[!]", line); }
void Error(const std::string& line) { AppendLine("[-]", line); }

std::string Snapshot() {
    std::lock_guard<std::mutex> lock(g_log_mu);
    return g_log;
}

}  // namespace Console

#include "utils/memory.hpp"

#include <Psapi.h>
#include <sstream>
#include <vector>

namespace Mem {

uintptr_t ModuleBase(const wchar_t* name) {
    return reinterpret_cast<uintptr_t>(GetModuleHandleW(name));
}

static std::vector<int> ParsePattern(const std::string& pat) {
    std::vector<int> bytes;
    std::istringstream ss(pat);
    std::string token;
    while (ss >> token) {
        if (token == "?" || token == "??") {
            bytes.push_back(-1);
        } else {
            bytes.push_back(static_cast<int>(std::stoul(token, nullptr, 16)));
        }
    }
    return bytes;
}

uintptr_t PatternScanRange(uintptr_t start, uintptr_t end, const std::string& pattern) {
    auto bytes = ParsePattern(pattern);
    if (bytes.empty() || end <= start) return 0;

    size_t pat_len = bytes.size();
    auto* p = reinterpret_cast<uint8_t*>(start);
    auto* stop = reinterpret_cast<uint8_t*>(end) - pat_len;

    for (auto* cur = p; cur <= stop; ++cur) {
        bool match = true;
        for (size_t i = 0; i < pat_len; ++i) {
            if (bytes[i] >= 0 && cur[i] != static_cast<uint8_t>(bytes[i])) {
                match = false;
                break;
            }
        }
        if (match) return reinterpret_cast<uintptr_t>(cur);
    }
    return 0;
}

uintptr_t PatternScan(uintptr_t base, const std::string& pattern, size_t scan_size) {
    if (!base) return 0;
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;

    uintptr_t end = base + (scan_size ? scan_size : nt->OptionalHeader.SizeOfImage);
    return PatternScanRange(base, end, pattern);
}

}  // namespace Mem

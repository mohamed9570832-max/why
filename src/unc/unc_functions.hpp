#pragma once

#include <cstdint>
#include <string>

namespace UnC {

void RegisterAllFunctions(uintptr_t L);
void ExecuteScript(const std::string& source, const std::string& chunkname);

}  // namespace UnC

#pragma once

#include <cstdint>
#include <string>

namespace Environment {

void Initialize(uintptr_t lua_state);
bool ExecuteString(const std::string& source, const std::string& chunkname);

}  // namespace Environment

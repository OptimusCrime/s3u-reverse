#pragma once

#include <vector>

namespace s3re::msvc6 {

// Starts a program; `arguments` begins with its own name. Nothing happens if it can't be started (always so in the portable program).
void StartProgram(const char* path, std::vector<const char*> arguments);
// The same, and ends this one. Returns only if it can't be started.
void ReplaceProgram(const char* path, std::vector<const char*> arguments);

}  // namespace s3re::msvc6

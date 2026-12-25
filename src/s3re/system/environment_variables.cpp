#include "system/environment_variables.h"

#include <windows.h>

namespace s3re {

std::uint32_t LauncherOption(const char* name, char* text, std::uint32_t bytes) noexcept {
    return GetEnvironmentVariableA(name, text, bytes);
}

bool HasLauncherOption(const char* name) noexcept { return GetEnvironmentVariableA(name, nullptr, 0) > 0; }

}  // namespace s3re

// The launcher's options (system/environment_variables.h).

#include "system/environment_variables.h"

#include "system/numbers.h"
#include "system/program.h"
#include "system/texts.h"

#include <cstdlib>

namespace s3re {

std::uint32_t LauncherOption(const char* name, char* text, std::uint32_t bytes) noexcept {
    const char* const value = std::getenv(name);
    if (value == nullptr) {
        SetLastSystemError(portable::kErrorNoSuchOption);
        return 0;
    }
    return portable::CopyOut(value, text, bytes);
}

bool HasLauncherOption(const char* name) noexcept { return LauncherOption(name, nullptr, 0) > 0; }

}  // namespace s3re

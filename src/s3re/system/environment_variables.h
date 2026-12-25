#pragma once

// The launcher's options: it passes them to the game as environment
// variables ("S3RE_SEED", ...; docs/tools/runtime_checks.md).

#include <cstdint>

namespace s3re {

// Purpose: copies an option's text; returns its length, 0 without it (or,
// when it doesn't fit, the bytes needed).
std::uint32_t LauncherOption(const char* name, char* text, std::uint32_t bytes) noexcept;

// Purpose: whether an option is given at all.
bool HasLauncherOption(const char* name) noexcept;

}  // namespace s3re

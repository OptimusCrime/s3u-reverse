#pragma once

// What win32_thread_members.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

void Win32_CApplication_DetachFromMedium(framework::CApplication* self, std::uint32_t all);

}  // namespace s3re::game

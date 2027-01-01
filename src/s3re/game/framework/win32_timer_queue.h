#pragma once

// What win32_timer_queue.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

void* Win32_CTimer_Create(framework::CTimer* self, SecurityAttributes* security, std::uint32_t manualReset, char* name);
std::uint32_t Win32_CTimer_StartPeriodic(framework::CTimer* self, std::uint32_t ms);

}  // namespace s3re::game

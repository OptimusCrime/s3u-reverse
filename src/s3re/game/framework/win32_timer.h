#pragma once

// Win32::CTimer's fields and the members other files call by our name
// (the menu thread's start creates and starts its
// timer). The members are in framework/win32_timer_queue.cpp.

#include "game/class_types.h"
#include "system/handles.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {
struct CEvent;
struct CTimer;
}  // namespace s3re::game::framework

namespace s3re::game {

// Win32::CTimer::Create (0x60d040) and StartPeriodic (0x60d3a0).
void* Win32_CTimer_Create(s3re::game::framework::CTimer* self, SecurityAttributes* security, std::uint32_t manualReset,
                          char* name);
std::uint32_t Win32_CTimer_StartPeriodic(s3re::game::framework::CTimer* self, std::uint32_t ms);

}  // namespace s3re::game

namespace s3re::game {

std::uint32_t Win32_CTimer_Start(framework::CTimer* self, const std::int64_t* due, std::uint32_t period,
                                 std::uint32_t resume);
std::uint32_t Win32_CTimer_Stop(framework::CTimer* self);

}  // namespace s3re::game

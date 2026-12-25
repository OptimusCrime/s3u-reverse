#pragma once

// Win32::CTimer's fields and the members other files call by our name
// (S3RE_CALL, game/call.h; the menu thread's start creates and starts its
// timer). The members are in framework/win32_timer_queue.cpp.

#include "system/handles.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {
struct CEvent;
struct CTimer;
}

namespace s3re::game {


// Win32::CTimer::Create (0x60d040) and StartPeriodic (0x60d3a0).
void* __fastcall Win32_CTimer_Create(s3re::game::framework::CTimer* self, void*, SecurityAttributes* security,
                                             std::uint32_t manualReset, char* name);
std::uint32_t __fastcall Win32_CTimer_StartPeriodic(s3re::game::framework::CTimer* self, void*, std::uint32_t ms);

}  // namespace s3re::game

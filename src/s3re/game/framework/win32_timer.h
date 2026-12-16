#pragma once

// Win32::CTimer's fields and the members other files call by our name
// (S3RE_CALL, game/call.h; the menu thread's start creates and starts its
// timer). The members are in framework/win32_timer_queue.cpp.

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {
struct CEvent;
}

namespace s3re::game {

#pragma pack(push, 1)
struct TimerFields {
    std::uint32_t vtable;    // +0x00
    std::uint32_t handle_part[6];  // +0x04 the CWin32Handle part (Set's this)
    s3re::game::framework::CEvent* event;     // +0x1c the CEvent the timer signals without a callback
    std::uint32_t creator;   // +0x20 a callback that creates the timer's handle (stdcall (a, b, c)), or 0
};
#pragma pack(pop)
static_assert(offsetof(TimerFields, event) == 0x1c);
static_assert(offsetof(TimerFields, creator) == 0x20);

// Win32::CTimer::Create (0x60d040) and StartPeriodic (0x60d3a0).
std::uint32_t __fastcall Win32_CTimer_Create(TimerFields* self, void*, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c);
std::uint32_t __fastcall Win32_CTimer_StartPeriodic(TimerFields* self, void*, std::uint32_t ms);

}  // namespace s3re::game

// Win32::CTimer's multimedia-timer callback (Win32\Synchronize.cpp).
//
// Win32::CTimer::TimeProc (0x0060d640): the TIMECALLBACK timeSetEvent
//   calls (CTimer::Start 0x60d0a0 passes it with the timer as dwUser):
//   stdcall (uTimerID, uMsg, dwUser, dw1, dw2), ret 14h; sets the timer's
//   CEvent (+0x1c) through CEvent::Set 0x42cf80, whose EAX it returns. No
//   function start in Ghidra's list (re/extra_functions.tsv, manual,
//   console-r12).

#include "game/framework/framework_layout.h"
#include "hooks.h"
#include "game/call.h"
#include "msvc6/virtual_class.h"
#include "game/framework/win32_api_idioms.h"

#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CEvent_Set(framework::CEvent* self, void* /*edx*/);  // framework/win32_synchronize.cpp

namespace {

constexpr std::uintptr_t kEventSet = 0x0042cf80;  // Win32::CEvent::Set (verified)

}  // namespace

// Purpose: Runs on the multimedia timer's thread when a timer started with
// timeSetEvent fires: wakes whoever waits on the timer by setting its event.
std::uint32_t __stdcall Win32_CTimer_TimeProc(std::uint32_t, std::uint32_t, std::uintptr_t user, std::uintptr_t,
                                              std::uintptr_t) {
    const auto* timer = framework::TimerUserObject<const framework::CTimer>(user);
    using SetFn = std::uint32_t(__fastcall*)(std::uintptr_t event, void* edx);
    return timer->event->Set();
}

using TimeProcFn = decltype(&Win32_CTimer_TimeProc);
S3RE_HOOK(0x0060d640, Win32_CTimer_TimeProc, TimeProcFn, Original_Win32_CTimer_TimeProc, Win32_CTimer_TimeProc);

}  // namespace s3re::game

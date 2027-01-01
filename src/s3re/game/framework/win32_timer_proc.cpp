// The multimedia timer's callback.

#include "game/framework/win32_timer_proc.h"
#include "game/framework/framework_layout.h"
#include "registration.h"
#include "game/call.h"
#include "msvc6/virtual_class.h"
#include "game/framework/win32_api_idioms.h"

#include <cstdint>

namespace s3re::game {

// Runs on the multimedia timer's thread when a timer started with timeSetEvent fires: wakes whoever waits on the timer
// by setting its event.
std::uint32_t Win32_CTimer_TimeProc(std::uint32_t, std::uint32_t, std::uintptr_t user, std::uintptr_t, std::uintptr_t) {
    auto* timer = framework::TimerUserObject<framework::CTimer>(user);
    return timer->event.Set();
}

S3RE_FUNCTION(0x0060d640, Win32_CTimer_TimeProc);

}  // namespace s3re::game

// Small members of Win32::CMessageQueue and Win32::CTimer (Win32\Classes.cpp,
// Win32\Synchronize.cpp; RTTI class names). All thiscall.
//
// Win32::CMessageQueue::Run (0x0060d6b0): () -> the result ProcessMessage
//   0x60d740 leaves in its out slot: calls ProcessMessage(&slot) until it
//   returns 1. The slot starts as `this` (the original reserves it with
//   `push ecx`).
// Win32::CMessageQueue::RunWithIdle (0x0060d6d0): () -> the same, but
//   only when PeekMessageA(&msg, 0, 0, 0, PM_NOREMOVE) sees a message;
//   otherwise the queue's virtual slot 1 (the idle work) runs first. The
//   out slot is an uninitialized local in the original (ProcessMessage
//   writes it before it returns 1), 0 in ours.
// Win32::CTimer::Create (0x0060d040): (a, b, c) ret 0xc: with a creator
//   callback at +0x20: handle = callback(a, b, c) (stdcall) and
//   CWin32Handle::Set(this + 4, handle, 1); else CEvent::Create(a, b, 0, c)
//   on the event +0x1c and Set(this + 4, the event's handle (its +4 part's
//   +4, Folded_GetMember4), 0). EAX: Set's.
// Win32::CTimer::StartPeriodic (0x0060d3a0): (ms) ret 4 -> CTimer::Start
//   0x60d0a0(&due, ms, 0) with due = ms * 10000 (a 32-bit product, sign
//   extended to 64 bits: 100 ns units).

#include "game/globals.h"
#include "hooks.h"
#include "system/handles.h"
#include "system/windowing.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/win32_timer.h"
#include "game/framework/thread_layout.h"
#include "msvc6/leftover_register.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CTimer_Start(framework::CTimer* self, void*, const std::int64_t* due,
                                            std::uint32_t period, std::uint32_t resume);  // framework/win32_timer.cpp

namespace {

constexpr std::uintptr_t kProcessMessage = 0x0060d740;  // Win32::CMessageQueue::ProcessMessage (original)
constexpr std::uintptr_t kHandleSet = 0x0060bf00;       // Win32::CWin32Handle::Set (verified)
constexpr std::uintptr_t kEventCreate = 0x0060c530;     // Win32::CEvent::Create (verified)
constexpr std::uintptr_t kGetMember4 = 0x00618250;      // Folded_GetMember4 (the handle of a CWin32Handle)
constexpr std::uintptr_t kTimerStart = 0x0060d0a0;      // Win32::CTimer::Start (original)
constexpr std::uint32_t kQuit = 1;                      // ProcessMessage's result that ends the loop
constexpr std::uint32_t kHundredNsPerMs = 10000;

}  // namespace

// Purpose: The message loop: handles messages until the quit message
// comes; returns its exit code.
std::uint32_t __fastcall Win32_CMessageQueue_Run(s3re::game::framework::CMessageQueue* self, void*) {
    std::uint32_t result = msvc6::PointerLeftover(self);
    while (self->ProcessMessage(&result) != kQuit) {
    }
    return result;
}

// Purpose: The message loop of a thread with idle work: runs the idle work
// whenever no message is waiting.
std::uint32_t __fastcall Win32_CMessageQueue_RunWithIdle(s3re::game::framework::CMessageQueue* self, void*) {
    std::uint32_t result = 0;
    for (;;) {
        QueuedMessage message;
        if (LookForMessage(&message, nullptr, 0, 0, kLeaveInQueue) != 0) {
            if (self->ProcessMessage(&result) == kQuit) {
                return result;
            }
        } else {
            self->OnIdle();
        }
    }
}

// Purpose: Creates the timer's Windows object: through its creator callback
// if it has one, else as its event.
void* __fastcall Win32_CTimer_Create(s3re::game::framework::CTimer* self, void*, SecurityAttributes* security,
                                             std::uint32_t manualReset, char* name) {
    framework::CWin32Handle* const handlePart = self;
    if (self->create_waitable_timer != nullptr) {
        void* const handle = self->create_waitable_timer(security, manualReset, name);
        return handlePart->Set(handle, 1);
    }
    self->event->Create(security, manualReset, 0, name);
    return handlePart->Set(self->event->GetHandle(), 0);
}

// Purpose: Starts the timer to fire every `ms` milliseconds (the first time
// after `ms`).
std::uint32_t __fastcall Win32_CTimer_StartPeriodic(s3re::game::framework::CTimer* self, void*, std::uint32_t ms) {
    const auto product = static_cast<std::int32_t>(ms * kHundredNsPerMs);
    const std::int64_t due = product;
    return S3RE_CALL(kTimerStart, Win32_CTimer_Start)(self, nullptr, &due, ms, 0);
}

using LoopFn = std::uint32_t(__fastcall*)(void* self, void* edx);

S3RE_HOOK(0x0060d6b0, Win32_CMessageQueue_Run, decltype(&Win32_CMessageQueue_Run), Original_Win32_CMessageQueue_Run, Win32_CMessageQueue_Run);
S3RE_HOOK(0x0060d6d0, Win32_CMessageQueue_RunWithIdle, decltype(&Win32_CMessageQueue_RunWithIdle), Original_Win32_CMessageQueue_RunWithIdle,
          Win32_CMessageQueue_RunWithIdle);
using TimerCreateFn = decltype(&Win32_CTimer_Create);
S3RE_HOOK(0x0060d040, Win32_CTimer_Create, TimerCreateFn, Original_Win32_CTimer_Create, Win32_CTimer_Create);
using StartPeriodicFn = decltype(&Win32_CTimer_StartPeriodic);
S3RE_HOOK(0x0060d3a0, Win32_CTimer_StartPeriodic, StartPeriodicFn, Original_Win32_CTimer_StartPeriodic,
          Win32_CTimer_StartPeriodic);

}  // namespace s3re::game

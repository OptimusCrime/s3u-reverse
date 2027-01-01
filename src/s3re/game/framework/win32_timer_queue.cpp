// Small members of the message queue and the timer.

#include "game/framework/win32_timer_queue.h"
#include "game/globals.h"
#include "registration.h"
#include "system/handles.h"
#include "system/windowing.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/win32_timer.h"
#include "game/framework/thread_layout.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kQuit = 1;  // ProcessMessage's result that ends the loop
constexpr std::uint32_t kHundredNsPerMs = 10000;

}  // namespace

// The message loop: handles messages until the quit message comes; returns its exit code.
std::uint32_t framework::CMessageQueue::Run() {
    std::uint32_t result = 0;
    while (ProcessMessage(&result) != kQuit) {
    }
    return result;
}

// The message loop of a thread with idle work: runs the idle work whenever no message is waiting.
std::uint32_t framework::CMessageQueue::RunWithIdle() {
    std::uint32_t result = 0;
    for (;;) {
        QueuedMessage message;
        if (LookForMessage(&message, nullptr, 0, 0, kLeaveInQueue) != 0) {
            if (ProcessMessage(&result) == kQuit) {
                return result;
            }
        } else {
            OnIdle();
        }
    }
}

// Creates the timer's Windows object: through its creator callback if it has one, else as its event.
void* Win32_CTimer_Create(s3re::game::framework::CTimer* self, SecurityAttributes* security, std::uint32_t manualReset,
                          char* name) {
    framework::CWin32Handle* const handlePart = self;
    if (self->create_waitable_timer != nullptr) {
        void* const handle = self->create_waitable_timer(security, manualReset, name);
        return handlePart->Set(handle, 1);
    }
    self->event.Create(security, manualReset, 0, name);
    return handlePart->Set(self->event.GetHandle(), 0);
}

// Starts the timer to fire every `ms` milliseconds (the first time after `ms`).
std::uint32_t Win32_CTimer_StartPeriodic(s3re::game::framework::CTimer* self, std::uint32_t ms) {
    const auto product = static_cast<std::int32_t>(ms * kHundredNsPerMs);
    const std::int64_t due = product;
    return Win32_CTimer_Start(self, &due, ms, 0);
}

S3RE_METHOD(0x0060d6b0, framework::CMessageQueue::Run);
S3RE_METHOD(0x0060d6d0, framework::CMessageQueue::RunWithIdle);
S3RE_FUNCTION(0x0060d040, Win32_CTimer_Create);
S3RE_FUNCTION(0x0060d3a0, Win32_CTimer_StartPeriodic);

}  // namespace s3re::game

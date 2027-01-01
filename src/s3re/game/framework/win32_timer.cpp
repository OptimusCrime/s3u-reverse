// A timer a thread can wait for, and the message queue's ProcessMessage (Win32\Synchronize.cpp). The timer is the
// system's waitable timer or, without one, a multimedia timer that sets an event from its callback.

#include "game/framework/win32_throwers.h"
#include "game/framework/win32_timer.h"
#include "game/framework/win32_timer_proc.h"
#include "game/strings.h"
#include "game/framework/win32_api_idioms.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "system/clock.h"
#include "system/program.h"
#include "system/windowing.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/replacements.h"
#include "msvc6/game_heap.h"
#include "game/framework/thread_layout.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

std::uint32_t Win32_CTimer_Stop(framework::CTimer* self);  // framework/win32_timer.cpp

namespace {

using framework::CTimer;

constexpr std::int64_t kHundredNsPerMs = 10000;
constexpr std::int64_t kMaxDelay = 0x7fffffff;
constexpr std::uint32_t kTimeOneShot = 0;   // TIME_ONESHOT
constexpr std::uint32_t kTimePeriodic = 1;  // TIME_PERIODIC

// Source lines (Win32\Synchronize.cpp).
constexpr std::uint32_t kLineKernel = 261;
constexpr std::uint32_t kLineBeginPeriod = 282;
constexpr std::uint32_t kLineEndPeriod = 308;
constexpr std::uint32_t kLineSetTimer = 362;
constexpr std::uint32_t kLineDueTime = 375;
constexpr std::uint32_t kLinePeriod = 382;
constexpr std::uint32_t kLineTimerId = 389;
constexpr std::uint32_t kLineCancelTimer = 413;
constexpr std::uint32_t kLineKillEvent = 420;
constexpr std::uint32_t kLineGetMessage = 567;

// A failed VERIFY: throws the system's last error.
void ThrowLastError(const GameText& expression, std::uint32_t line) {
    std::string location = texts::kEmpty.c_str();
    const std::uint32_t error = LastSystemError();
    Win32_ThrowWin32Error(expression.c_str(), texts::kSynchronizeFile.c_str(), line, error, &location);
}

void ThrowMMError(const GameText& expression, std::uint32_t line, std::uint32_t code) {
    Win32_ThrowMMError(expression.c_str(), texts::kSynchronizeFile.c_str(), line, code);
}

void Assert(const GameText& expression, std::uint32_t line) {
    Win32_ThrowAssertmentFailed(expression.c_str(), texts::kSynchronizeFile.c_str(), line);
}

// A system function by name, as its type (null when the system has none).
template <typename Fn>
Fn Proc(void* module, const GameText& name) {
    return framework::ProcedureAs<Fn>(FunctionInLibrary(module, name.c_str()));
}

}  // namespace

std::uint32_t Win32_CTimer_Start(CTimer* self, const std::int64_t* due, std::uint32_t period, std::uint32_t resume);

S3RE_METHOD(0x0060cc70, framework::CTimer::CTimer);
S3RE_FUNCTION(0x0060d0a0, Win32_CTimer_Start);
S3RE_FUNCTION(0x0060d3e0, Win32_CTimer_Stop);
S3RE_METHOD(0x0060d740, framework::CMessageQueue::ProcessMessage);

framework::CTimer::CTimer(std::uint32_t resolution_)
    : CWin32Waitable(nullptr, 0),
      resolution(resolution_),
      timer_id(0),
      create_waitable_timer(nullptr),
      open_waitable_timer(nullptr),
      set_waitable_timer(nullptr),
      cancel_waitable_timer(nullptr) {
    void* const kernel = LoadedLibrary(texts::kKernel32.c_str());
    if (kernel == nullptr) {
        ThrowLastError(texts::kVerifyKernelNotNull, kLineKernel);
    }
    create_waitable_timer = Proc<CTimer::CreateWaitableTimerFn>(kernel, texts::kCreateWaitableTimerA);
    if (create_waitable_timer != nullptr) {
        open_waitable_timer = Proc<CTimer::OpenWaitableTimerFn>(kernel, texts::kOpenWaitableTimerA);
        set_waitable_timer = Proc<CTimer::SetWaitableTimerFn>(kernel, texts::kSetWaitableTimer);
        cancel_waitable_timer = Proc<CTimer::CancelWaitableTimerFn>(kernel, texts::kCancelWaitableTimer);
        return;
    }
    if (resolution != 0) {
        const std::uint32_t result = AskForFineTimers(resolution);
        if (result != 0) {
            ThrowMMError(texts::kErrorCheck, kLineBeginPeriod, result);
        }
    }
}

framework::CTimer::~CTimer() noexcept(false) {
    if (create_waitable_timer == nullptr) {
        if (timer_id != 0) {
            Win32_CTimer_Stop(this);
        }
        if (resolution != 0) {
            const std::uint32_t result = EndFineTimers(resolution);
            if (result != 0) {
                ThrowMMError(texts::kErrorCheck, kLineEndPeriod, result);
            }
        }
    }
}

// Starts the timer: first after `due` (100 ns units), then every `period` milliseconds (0: once).
std::uint32_t Win32_CTimer_Start(CTimer* self, const std::int64_t* due, std::uint32_t period, std::uint32_t resume) {
    if (self->create_waitable_timer != nullptr) {
        const std::uint32_t result = self->set_waitable_timer(self->handle, due, period, nullptr, nullptr, resume);
        if (result == 0) {
            ThrowLastError(texts::kVerifyRes, kLineSetTimer);
        }
        return result;
    }
    if (self->timer_id != 0) {
        Win32_CTimer_Stop(self);
    }
    if (*due / kHundredNsPerMs >= kMaxDelay) {
        Assert(texts::kAssertDueTime32Bit, kLineDueTime);
    }
    const auto delay = static_cast<std::uint32_t>(*due / kHundredNsPerMs);
    std::uint32_t flags = kTimeOneShot;
    if (period != 0) {
        flags = kTimePeriodic;
        if (period != delay) {
            Assert(texts::kAssertDueTimePeriod, kLinePeriod);
        }
    }
    self->timer_id = StartTimer(delay, 0, &Win32_CTimer_TimeProc, framework::TimerUserValueOf(self), flags);
    DebugLog(texts::kTimeSetEventLog, self->timer_id, delay, flags);
    if (self->timer_id == 0) {
        ThrowMMError(texts::kVerifyTimerId, kLineTimerId, 0);
    }
    return self->timer_id;
}

// Stops the timer.
std::uint32_t Win32_CTimer_Stop(CTimer* self) {
    if (self->create_waitable_timer != nullptr) {
        const std::uint32_t result = self->cancel_waitable_timer(self->handle);
        if (result == 0) {
            ThrowLastError(texts::kVerifyRes, kLineCancelTimer);
        }
        return result;
    }
    const std::uint32_t result = StopTimer(self->timer_id);
    if (result != 0) {
        ThrowMMError(texts::kErrorCheck, kLineKillEvent, result);
    }
    self->timer_id = 0;
    return 0;
}

// Waits for the thread's next Windows message and handles it; returns 1 when the quit message came.
std::uint32_t framework::CMessageQueue::ProcessMessage(std::uint32_t* quitCode) {
    QueuedMessage message;
    const int result = NextMessage(&message, window, 0, 0);
    if (result == -1) {
        ThrowLastError(texts::kVerifyGetMessage, kLineGetMessage);
    }
    if (result == 0) {
        if (quitCode != nullptr) {
            *quitCode = static_cast<std::uint32_t>(message.w);  // x64-ok: a number, no address
        }
        return 1;
    }
    MakeCharacters(&message);
    if (message.window == nullptr) {
        OnThreadMessage(message.message, message.w, static_cast<std::uintptr_t>(message.l));
    }
    DeliverMessage(&message);
    return 0;
}

}  // namespace s3re::game

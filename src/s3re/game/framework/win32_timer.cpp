// Win32::CTimer's lifetime and its Start / Stop, and Win32::CMessageQueue::
// ProcessMessage (Win32\Synchronize.cpp, Win32\synchronize.ipp; RTTI class
// names; console-r10). All thiscall. Every failure check is the framework's
// VERIFY (see win32_synchronize.cpp): ThrowWin32Error with GetLastError()
// and an empty location; ThrowMMError for the multimedia timer calls.
//
// CTimer (0x30 bytes, framework::CTimer): a CWin32Waitable (+0, vtable 0x65d6e4;
// its CWin32Handle part at +4 with vtable 0x65d6d8, the handle at +8) that
// is either a waitable timer (Windows 98 / NT: CreateWaitableTimerA exists
// in Kernel32) or, without one, a multimedia timer (timeSetEvent) that sets
// an event (+0x1c) from its callback 0x60d640.
//
// Win32::CTimer::CTimer (0x0060cc70): (resolution) ret 4 -> this:
//   CWin32Waitable(0, 0) 0x60bf50; +0x14 = resolution, +0x18..+0x2c = 0, the
//   vtables. hKernel = GetModuleHandleA("Kernel32") (VERIFY "hKernel !=
//   NULL", line 261). +0x20 = GetProcAddress(hKernel,
//   "CreateWaitableTimerA"); if found, +0x24 / +0x28 / +0x2c = the
//   addresses of OpenWaitableTimerA, SetWaitableTimer, CancelWaitableTimer.
//   Otherwise: a non-zero resolution is passed to timeBeginPeriod (a non-0
//   result: ThrowMMError("error check", line 282)), and +0x1c = new CEvent
//   (0x14 bytes, 0x60c510; null: ThrowOutOfMemory("lpEvent", line 286)).
// Win32::CTimer::~CTimer (0x0060cfa0): this = the object + 4 (the
//   CWin32Handle part; the scalar deleting destructor 0x60cf70 passes it):
//   vtables back; without waitable timers: Stop() if a timer id (+0x18) is
//   set, the event deleted (its +4 part's vtable slot 0 with 1),
//   timeEndPeriod(resolution) if it is non-zero (ThrowMMError line 308);
//   then ~CWin32Waitable 0x60bfe0 on this. EAX: that one's.
// Win32::CTimer::Start (0x0060d0a0): (const int64* due (100 ns units),
//   period ms, resume) ret 0xc:
//   waitable: VERIFY(res = SetWaitableTimer(+8, due, period, 0, 0,
//     resume)) as "res", line 362; EAX = res.
//   multimedia: Stop() if a timer runs; delay = *due / 10000 (signed 64
//     bit, __alldiv), asserted below 0x7fffffff ("For due times of more
//     than 32bit use Windows NT", line 375); a non-zero period must equal
//     the delay ("For different due time and period use Windows NT", line
//     382); +0x18 = timeSetEvent(delay, 0, TimeProc 0x60d640, this,
//     period != 0 ? TIME_PERIODIC : TIME_ONESHOT), DebugLog'd; 0:
//     ThrowMMError("iTimerId != NULL", line 389, 0). EAX = the id.
// Win32::CTimer::Stop (0x0060d3e0): () -> waitable: VERIFY(res =
//   CancelWaitableTimer(+8)) line 413, EAX = res; multimedia:
//   timeKillEvent(+0x18) (non-0: ThrowMMError line 420), +0x18 = 0, EAX 0.
// Win32::CMessageQueue::ProcessMessage (0x0060d740): (int* quitCode) ret 4
//   -> 1 on WM_QUIT (its wParam stored when quitCode isn't null), else 0:
//   GetMessageA(&msg, +4 (a window filter), 0, 0) (VERIFY "retval != -1",
//   line 567); TranslateMessage; a thread message (no window) also goes to
//   the queue's virtual slot 2 (message, wParam, lParam); DispatchMessageA.
//
// The original's code after the throwers (which never return) destroys the
// location string again; ours stops there (the emulator spec exempts those
// blocks).

#include "game/framework/exception_strings.h"
#include "game/framework/win32_api_idioms.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "system/clock.h"
#include "system/program.h"
#include "system/windowing.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/replacements.h"
#include "msvc6/game_heap.h"
#include "game/framework/thread_layout.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp
void __fastcall Win32_ThrowMMError(const char* text, const char* file, std::int32_t line,
                                   std::uint32_t code);  // framework/win32_throwers.cpp
s3re::game::framework::CWin32Waitable* __fastcall Win32_CWin32Waitable_Construct(s3re::game::framework::CWin32Waitable* self, void* /*edx*/, void* handle,
                                           std::uint32_t b);                 // framework/win32_classes.cpp
void __fastcall Win32_CWin32Waitable_Destroy(s3re::game::framework::CWin32Handle* self, void*);    // framework/win32_thread_destructors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);                   // framework/win32_errors.cpp
std::uint32_t __fastcall Win32_CTimer_Stop(framework::CTimer* self, void*);  // framework/win32_timer.cpp
std::uint32_t __stdcall Win32_CTimer_TimeProc(std::uint32_t id, std::uint32_t message, std::uintptr_t user,
                                              std::uintptr_t reserved1, std::uintptr_t reserved2);  // framework/win32_timer_proc.cpp

namespace {

using framework::CTimer;
using msvc6::String;

constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;
constexpr std::uintptr_t kThrowMMError = 0x006112a0;
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;
constexpr std::uintptr_t kHandleClose = 0x0060bf20;  // Win32::CWin32Handle::Close
constexpr std::uintptr_t kEventConstruct = 0x0060c510;  // Win32::CEvent::CEvent
constexpr std::uintptr_t kTimerStop = 0x0060d3e0;  // Win32::CTimer::Stop (called through its address)
S3RE_CODE_CONSTANT std::uintptr_t kTimeProc = S3RE_CODE(0x0060d640, Win32_CTimer_TimeProc);   // the multimedia timer's callback (sets the event)
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;

constexpr std::uint32_t kEventSize = sizeof(framework::CEvent);  // 0x14
constexpr std::int64_t kHundredNsPerMs = 10000;
constexpr std::int64_t kMaxDelay = 0x7fffffff;
constexpr std::uint32_t kTimeOneShot = 0;   // TIME_ONESHOT
constexpr std::uint32_t kTimePeriodic = 1;  // TIME_PERIODIC

// Source lines (Win32\Synchronize.cpp).
constexpr std::uint32_t kLineKernel = 261;
constexpr std::uint32_t kLineBeginPeriod = 282;
constexpr std::uint32_t kLineEvent = 286;
constexpr std::uint32_t kLineEndPeriod = 308;
constexpr std::uint32_t kLineSetTimer = 362;
constexpr std::uint32_t kLineDueTime = 375;
constexpr std::uint32_t kLinePeriod = 382;
constexpr std::uint32_t kLineTimerId = 389;
constexpr std::uint32_t kLineCancelTimer = 413;
constexpr std::uint32_t kLineKillEvent = 420;
constexpr std::uint32_t kLineGetMessage = 567;

using Member1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Member3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c);

// VERIFY failed: ThrowWin32Error with GetLastError() and the empty location.
void ThrowLastError(const GameText& expression, std::uint32_t line) {
    String location;
    framework::MakeEmpty(&location, 0);
    framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(), 0);
    const std::uint32_t error = LastSystemError();
    framework::DestroyedOnUnwind(&location, [&] {  // (the EH state of the location, b2-part4)
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
            expression.c_str(), texts::kSynchronizeFile.c_str(), line, error, &location);
    });
    framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
}

void ThrowMMError(const GameText& expression, std::uint32_t line, std::uint32_t code) {
    S3RE_CALL(kThrowMMError, Win32_ThrowMMError)(expression.c_str(), texts::kSynchronizeFile.c_str(),
                                                                 line, code);
}

void Assert(const GameText& expression, std::uint32_t line) {
    S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
        expression.c_str(), texts::kSynchronizeFile.c_str(), line);
}

// A Kernel32 function by name, as its type (null when Windows has none).
template <typename Fn>
Fn Proc(void* module, const GameText& name) {
    return framework::ProcedureAs<Fn>(FunctionInLibrary(module, name.c_str()));
}

}  // namespace

CTimer* __fastcall Win32_CTimer_Construct(CTimer* self, void* edx, std::uint32_t resolution);
void __fastcall Win32_CTimer_Destroy(s3re::game::framework::CWin32Handle* handlePart, void* edx);
std::uint32_t __fastcall Win32_CTimer_Start(CTimer* self, void* edx, const std::int64_t* due, std::uint32_t period,
                                            std::uint32_t resume);
std::uint32_t __fastcall Win32_CTimer_Stop(CTimer* self, void* edx);
std::uint32_t __fastcall Win32_CMessageQueue_ProcessMessage(s3re::game::framework::CMessageQueue* self, void* edx, std::uint32_t* quitCode);

using DestroyFn = std::uint32_t(__fastcall*)(void* handlePart, void* edx);

using ConstructFn = decltype(&Win32_CTimer_Construct);
S3RE_HOOK(0x0060cc70, Win32_CTimer_Construct, ConstructFn, Original_Win32_CTimer_Construct, Win32_CTimer_Construct);
S3RE_HOOK(0x0060cfa0, Win32_CTimer_Destroy, decltype(&Win32_CTimer_Destroy), Original_Win32_CTimer_Destroy, Win32_CTimer_Destroy);
using StartFn = decltype(&Win32_CTimer_Start);
S3RE_HOOK(0x0060d0a0, Win32_CTimer_Start, StartFn, Original_Win32_CTimer_Start, Win32_CTimer_Start);
using StopFn = decltype(&Win32_CTimer_Stop);
S3RE_HOOK(0x0060d3e0, Win32_CTimer_Stop, StopFn, Original_Win32_CTimer_Stop, Win32_CTimer_Stop);
using ProcessMessageFn = decltype(&Win32_CMessageQueue_ProcessMessage);
S3RE_HOOK(0x0060d740, Win32_CMessageQueue_ProcessMessage, ProcessMessageFn,
          Original_Win32_CMessageQueue_ProcessMessage, Win32_CMessageQueue_ProcessMessage);

// Purpose: builds a timer the game's threads wait on (the logic, drawing
// and network threads each have one): a waitable timer where Windows has
// them, else a multimedia timer that sets an event.
CTimer* __fastcall Win32_CTimer_Construct(CTimer* self, void*, std::uint32_t resolution) {
    return ::new (self) CTimer(resolution);
}

namespace {

// The event a multimedia timer sets, built with the game's operator new (the
// block freed if CEvent's constructor throws, EH state 6), or null.
framework::CEvent* NewEvent() {
    void* const block = S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kEventSize);
    framework::CEvent* event = nullptr;
    if (block != nullptr) {
        S3RE_TRY {
            event = static_cast<framework::CEvent*>(block)->Construct();
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                msvc6::GameOperatorDelete(block);
            }
        } S3RE_END;
    }
    return event;
}

}  // namespace

// (When a check throws, the CWin32Waitable built so far is destroyed, as in the
// original's unwind map.)
framework::CTimer::CTimer(std::uint32_t resolution_)
    : CWin32Waitable(nullptr, 0),
      resolution(resolution_),
      timer_id(0),
      event(nullptr),
      create_waitable_timer(nullptr),
      open_waitable_timer(nullptr),
      set_waitable_timer(nullptr),
      cancel_waitable_timer(nullptr) {
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCTimer);
    S3RE_ORIGINAL_VTABLE(handlePart, kCTimer_handle);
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
    event = NewEvent();
    if (event == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
            texts::kLpEvent.c_str(), texts::kSynchronizeFile.c_str(), kLineEvent);
    }
}

// Purpose: destroys a timer: stops a running multimedia timer, deletes its
// event and gives the timer resolution back.
void __fastcall Win32_CTimer_Destroy(s3re::game::framework::CWin32Handle* handlePart, void*) {
    framework::ObjectOfHandle<CTimer>(handlePart)->CTimer::~CTimer();
}

framework::CTimer::~CTimer() noexcept(false) {
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCTimer);
    S3RE_ORIGINAL_VTABLE(handlePart, kCTimer_handle);
    if (create_waitable_timer == nullptr) {
        if (timer_id != 0) {
            S3RE_CALL(kTimerStop, Win32_CTimer_Stop)(this, nullptr);
        }
        if (event != nullptr) {
            delete event;
        }
        if (resolution != 0) {
            const std::uint32_t result = EndFineTimers(resolution);
            if (result != 0) {
                ThrowMMError(texts::kErrorCheck, kLineEndPeriod, result);
            }
        }
    }
}

// Purpose: starts the timer: first after `due` (100 ns units), then every
// `period` milliseconds (0: once).
std::uint32_t __fastcall Win32_CTimer_Start(CTimer* self, void*, const std::int64_t* due, std::uint32_t period,
                                            std::uint32_t resume) {
    if (self->create_waitable_timer != nullptr) {
        const std::uint32_t result =
            self->set_waitable_timer(self->handle, due, period, nullptr, nullptr, resume);
        if (result == 0) {
            ThrowLastError(texts::kVerifyRes, kLineSetTimer);
        }
        return result;
    }
    if (self->timer_id != 0) {
        S3RE_CALL(kTimerStop, Win32_CTimer_Stop)(self, nullptr);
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
    self->timer_id =
        StartTimer(delay, 0, S3RE_CALL(kTimeProc, Win32_CTimer_TimeProc), framework::TimerUserValueOf(self),
                                     flags);
    GameDebugLog(texts::kTimeSetEventLog, self->timer_id, delay, flags);
    if (self->timer_id == 0) {
        ThrowMMError(texts::kVerifyTimerId, kLineTimerId, 0);
    }
    return self->timer_id;
}

// Purpose: stops the timer.
std::uint32_t __fastcall Win32_CTimer_Stop(CTimer* self, void*) {
    if (self->create_waitable_timer != nullptr) {
        const std::uint32_t result =
            self->cancel_waitable_timer(self->handle);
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

// Purpose: waits for the thread's next Windows message and handles it;
// returns 1 when the quit message came.
std::uint32_t __fastcall Win32_CMessageQueue_ProcessMessage(s3re::game::framework::CMessageQueue* self, void*, std::uint32_t* quitCode) {
    QueuedMessage message;
    const int result = NextMessage(&message, self->window, 0, 0);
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
        self->OnThreadMessage(message.message, message.w, static_cast<std::uintptr_t>(message.l));
    }
    DeliverMessage(&message);
    return 0;
}

}  // namespace s3re::game

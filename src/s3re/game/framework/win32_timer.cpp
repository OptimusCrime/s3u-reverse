// Win32::CTimer's lifetime and its Start / Stop, and Win32::CMessageQueue::
// ProcessMessage (Win32\Synchronize.cpp, Win32\synchronize.ipp; RTTI class
// names; console-r10). All thiscall. Every failure check is the framework's
// VERIFY (see win32_synchronize.cpp): ThrowWin32Error with GetLastError()
// and an empty location; ThrowMMError for the multimedia timer calls.
//
// CTimer (0x30 bytes, framework::CTimer): a CWaitable (+0, vtable 0x65d6e4;
// its CWin32Handle part at +4 with vtable 0x65d6d8, the handle at +8) that
// is either a waitable timer (Windows 98 / NT: CreateWaitableTimerA exists
// in Kernel32) or, without one, a multimedia timer (timeSetEvent) that sets
// an event (+0x1c) from its callback 0x60d640.
//
// Win32::CTimer::CTimer (0x0060cc70): (resolution) ret 4 -> this:
//   CWaitable(0, 0) 0x60bf50; +0x14 = resolution, +0x18..+0x2c = 0, the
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
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "test/fake_win32.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/replacements.h"
#include "msvc6/game_heap.h"
#include "game/framework/thread_layout.h"

#include <windows.h>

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
s3re::game::framework::CWaitable* __fastcall Win32_CWaitable_Construct(s3re::game::framework::CWaitable* self, void* /*edx*/, std::uint32_t handle,
                                           std::uint32_t b);                 // framework/win32_classes.cpp
std::uint32_t __fastcall Win32_CWin32Waitable_Destroy(void* self, void*);    // framework/win32_thread_destructors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);                   // framework/win32_errors.cpp
std::uint32_t __fastcall Win32_CTimer_Stop(framework::CTimer* self, void*);  // framework/win32_timer.cpp

namespace {

using framework::CTimer;
using msvc6::String;

constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;
constexpr std::uintptr_t kThrowMMError = 0x006112a0;
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;
constexpr std::uintptr_t kWaitableConstruct = 0x0060bf50;  // Win32::CWaitable::CWaitable(handle, b)
constexpr std::uintptr_t kWin32WaitableDestroy = 0x0060bfe0;  // Win32::CWin32Waitable::~CWin32Waitable
constexpr std::uintptr_t kEventConstruct = 0x0060c510;  // Win32::CEvent::CEvent
constexpr std::uintptr_t kTimerStop = 0x0060d3e0;  // Win32::CTimer::Stop (called through its address)
S3RE_CODE_CONSTANT std::uintptr_t kTimeProc = S3RE_CODE(0x0060d640, Win32_CTimer_TimeProc);   // the multimedia timer's callback (sets the event)
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;
constexpr std::uintptr_t kDebugLog = 0x00428720;

const std::uint32_t kTimerVtable = vtables::kCTimer;
const std::uint32_t kHandleVtable = vtables::kCTimer_handle;
constexpr std::uint32_t kEventSize = 0x14;
constexpr std::int64_t kHundredNsPerMs = 10000;
constexpr std::int64_t kMaxDelay = 0x7fffffff;
constexpr std::uint32_t kTimeOneShot = 0;   // TIME_ONESHOT
constexpr std::uint32_t kTimePeriodic = 1;  // TIME_PERIODIC
constexpr std::uint32_t kSlotThreadMessage = 2;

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

using ThrowWin32ErrorFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                            std::uint32_t error, const String* location);
using ThrowCodeFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                      std::uint32_t code);
using ThrowPlaceFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line);
using MemberFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Member1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Member2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c);
using OperatorNewFn = void*(__cdecl*)(std::uint32_t size);
using DebugLogFn = void(__cdecl*)(const char* format, ...);
using SetWaitableTimerFn = std::uint32_t(__stdcall*)(std::uint32_t handle, const std::int64_t* due,
                                                     std::uint32_t period, void* routine, void* argument,
                                                     std::uint32_t resume);
using CancelWaitableTimerFn = std::uint32_t(__stdcall*)(std::uint32_t handle);

std::uint32_t AddressOf(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

template <typename T>
T* PointerAt(std::uint32_t address) {
    return reinterpret_cast<T*>(static_cast<std::uintptr_t>(address));
}

// VERIFY failed: ThrowWin32Error with GetLastError() and the empty location.
void ThrowLastError(const GameText& expression, std::uint32_t line) {
    String location;
    framework::MakeEmpty(&location, 0);
    framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(), 0);
    const std::uint32_t error = g_importGetLastError.get()();
    framework::DestroyedOnUnwind(&location, [&] {  // (the EH state of the location, b2-part4)
        S3RE_CALL_AS(kThrowWin32Error, Win32_ThrowWin32Error, ThrowWin32ErrorFn)(
            expression.c_str(), texts::kSynchronizeFile.c_str(), line, error, &location);
    });
    framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
}

void ThrowMMError(const GameText& expression, std::uint32_t line, std::uint32_t code) {
    S3RE_CALL_AS(kThrowMMError, Win32_ThrowMMError, ThrowCodeFn)(expression.c_str(), texts::kSynchronizeFile.c_str(),
                                                                 line, code);
}

void Assert(const GameText& expression, std::uint32_t line) {
    S3RE_CALL_AS(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed, ThrowPlaceFn)(
        expression.c_str(), texts::kSynchronizeFile.c_str(), line);
}

std::uint32_t Proc(void* module, const GameText& name) {
    return AddressOf(reinterpret_cast<const void*>(g_importGetProcAddress.get()(module, name.c_str())));
}

void ConstructBody(CTimer* self, std::uint32_t resolution);
void DestroyBody(void* handlePart);

}  // namespace

CTimer* __fastcall Win32_CTimer_Construct(CTimer* self, void* edx, std::uint32_t resolution);
std::uint32_t __fastcall Win32_CTimer_Destroy(void* handlePart, void* edx);
std::uint32_t __fastcall Win32_CTimer_Start(CTimer* self, void* edx, const std::int64_t* due, std::uint32_t period,
                                            std::uint32_t resume);
std::uint32_t __fastcall Win32_CTimer_Stop(CTimer* self, void* edx);
std::uint32_t __fastcall Win32_CMessageQueue_ProcessMessage(s3re::game::framework::CMessageQueue* self, void* edx, std::uint32_t* quitCode);

using ConstructFn = CTimer*(__fastcall*)(CTimer* self, void* edx, std::uint32_t resolution);
using DestroyFn = std::uint32_t(__fastcall*)(void* handlePart, void* edx);
using StartFn = std::uint32_t(__fastcall*)(CTimer* self, void* edx, const std::int64_t* due, std::uint32_t period,
                                           std::uint32_t resume);
using StopFn = std::uint32_t(__fastcall*)(CTimer* self, void* edx);
using ProcessMessageFn = std::uint32_t(__fastcall*)(s3re::game::framework::CMessageQueue* self, void* edx, std::uint32_t* quitCode);

S3RE_HOOK(0x0060cc70, Win32_CTimer_Construct, ConstructFn, Original_Win32_CTimer_Construct, Win32_CTimer_Construct);
S3RE_HOOK(0x0060cfa0, Win32_CTimer_Destroy, DestroyFn, Original_Win32_CTimer_Destroy, Win32_CTimer_Destroy);
S3RE_HOOK(0x0060d0a0, Win32_CTimer_Start, StartFn, Original_Win32_CTimer_Start, Win32_CTimer_Start);
S3RE_HOOK(0x0060d3e0, Win32_CTimer_Stop, StopFn, Original_Win32_CTimer_Stop, Win32_CTimer_Stop);
S3RE_HOOK(0x0060d740, Win32_CMessageQueue_ProcessMessage, ProcessMessageFn,
          Original_Win32_CMessageQueue_ProcessMessage, Win32_CMessageQueue_ProcessMessage);

// Purpose: builds a timer the game's threads wait on (the logic, drawing
// and network threads each have one): a waitable timer where Windows has
// them, else a multimedia timer that sets an event.
CTimer* __fastcall Win32_CTimer_Construct(CTimer* self, void*, std::uint32_t resolution) {
    S3RE_CALL_AS(kWaitableConstruct, Win32_CWaitable_Construct, Member2Fn)(self, nullptr, 0, 0);
    // As the original's unwind map: when a check throws, the CWaitable base
    // built so far is destroyed (~CWin32Waitable on the +4 part).
    __try {
        ConstructBody(self, resolution);
    } __finally {
        if (AbnormalTermination()) {
            S3RE_CALL_AS(kWin32WaitableDestroy, Win32_CWin32Waitable_Destroy, MemberFn)(&self->handle, nullptr);
        }
    }
    return self;
}

namespace {

void ConstructBody(CTimer* self, std::uint32_t resolution) {
    self->resolution = resolution;
    self->timer_id = 0;
    self->event = 0;
    self->create_waitable_timer = 0;
    self->open_waitable_timer = 0;
    self->set_waitable_timer = 0;
    self->cancel_waitable_timer = 0;
    self->vtable = kTimerVtable;
    self->handle.vtable = kHandleVtable;
    void* const kernel = g_importGetModuleHandleA.get()(texts::kKernel32.c_str());
    if (kernel == nullptr) {
        ThrowLastError(texts::kVerifyKernelNotNull, kLineKernel);
    }
    self->create_waitable_timer = Proc(kernel, texts::kCreateWaitableTimerA);
    if (self->create_waitable_timer != 0) {
        self->open_waitable_timer = Proc(kernel, texts::kOpenWaitableTimerA);
        self->set_waitable_timer = Proc(kernel, texts::kSetWaitableTimer);
        self->cancel_waitable_timer = Proc(kernel, texts::kCancelWaitableTimer);
        return;
    }
    if (self->resolution != 0) {
        const std::uint32_t result = g_importTimeBeginPeriod.get()(self->resolution);
        if (result != 0) {
            ThrowMMError(texts::kErrorCheck, kLineBeginPeriod, result);
        }
    }
    void* const block = S3RE_CALL_AS(kOperatorNew, msvc6::Crt_OperatorNew, OperatorNewFn)(kEventSize);
    std::uint32_t event = 0;
    if (block != nullptr) {
        __try {  // the block freed if CEvent's constructor throws (EH state 6)
            event = static_cast<std::uint32_t>(
                reinterpret_cast<std::uintptr_t>(reinterpret_cast<framework::CEvent*>(block)->Construct()));
        } __finally {
            if (AbnormalTermination()) {
                msvc6::GameOperatorDelete(block);
            }
        }
    }
    self->event = event;
    if (self->event == 0) {
        S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, ThrowPlaceFn)(
            texts::kLpEvent.c_str(), texts::kSynchronizeFile.c_str(), kLineEvent);
    }
}

}  // namespace

// Purpose: destroys a timer: stops a running multimedia timer, deletes its
// event and gives the timer resolution back.
std::uint32_t __fastcall Win32_CTimer_Destroy(void* handlePart, void*) {
    // The base is destroyed also when a check throws (the original's unwind
    // map, state 0).
    std::uint32_t result = 0;
    __try {
        DestroyBody(handlePart);
    } __finally {
        result = S3RE_CALL_AS(kWin32WaitableDestroy, Win32_CWin32Waitable_Destroy, MemberFn)(handlePart, nullptr);
    }
    return result;
}

namespace {

void DestroyBody(void* handlePart) {
    auto* self = reinterpret_cast<CTimer*>(static_cast<std::uint8_t*>(handlePart) - offsetof(CTimer, handle));
    self->vtable = kTimerVtable;
    self->handle.vtable = kHandleVtable;
    if (self->create_waitable_timer == 0) {
        if (self->timer_id != 0) {
            S3RE_CALL_AS(kTimerStop, Win32_CTimer_Stop, MemberFn)(self, nullptr);
        }
        if (self->event != 0) {
            void* const eventPart = PointerAt<std::uint8_t>(self->event) + 4;
            const auto* vtable = *static_cast<const std::uint32_t* const*>(eventPart);
            reinterpret_cast<Member1Fn>(vtable[0])(eventPart, nullptr, 1);  // the deleting destructor
        }
        if (self->resolution != 0) {
            const std::uint32_t result = g_importTimeEndPeriod.get()(self->resolution);
            if (result != 0) {
                ThrowMMError(texts::kErrorCheck, kLineEndPeriod, result);
            }
        }
    }
}

}  // namespace

// Purpose: starts the timer: first after `due` (100 ns units), then every
// `period` milliseconds (0: once).
std::uint32_t __fastcall Win32_CTimer_Start(CTimer* self, void*, const std::int64_t* due, std::uint32_t period,
                                            std::uint32_t resume) {
    if (self->create_waitable_timer != 0) {
        const std::uint32_t result = reinterpret_cast<SetWaitableTimerFn>(static_cast<std::uintptr_t>(self->set_waitable_timer))(
            self->handle.handle, due, period, nullptr, nullptr, resume);
        if (result == 0) {
            ThrowLastError(texts::kVerifyRes, kLineSetTimer);
        }
        return result;
    }
    if (self->timer_id != 0) {
        S3RE_CALL_AS(kTimerStop, Win32_CTimer_Stop, MemberFn)(self, nullptr);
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
        g_importTimeSetEvent.get()(delay, 0, reinterpret_cast<void*>(kTimeProc), AddressOf(self), flags);
    S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, DebugLogFn)(texts::kTimeSetEventLog.c_str(), self->timer_id, delay, flags);
    if (self->timer_id == 0) {
        ThrowMMError(texts::kVerifyTimerId, kLineTimerId, 0);
    }
    return self->timer_id;
}

// Purpose: stops the timer.
std::uint32_t __fastcall Win32_CTimer_Stop(CTimer* self, void*) {
    if (self->create_waitable_timer != 0) {
        const std::uint32_t result =
            reinterpret_cast<CancelWaitableTimerFn>(static_cast<std::uintptr_t>(self->cancel_waitable_timer))(
                self->handle.handle);
        if (result == 0) {
            ThrowLastError(texts::kVerifyRes, kLineCancelTimer);
        }
        return result;
    }
    const std::uint32_t result = g_importTimeKillEvent.get()(self->timer_id);
    if (result != 0) {
        ThrowMMError(texts::kErrorCheck, kLineKillEvent, result);
    }
    self->timer_id = 0;
    return 0;
}

// Purpose: waits for the thread's next Windows message and handles it;
// returns 1 when the quit message came.
std::uint32_t __fastcall Win32_CMessageQueue_ProcessMessage(s3re::game::framework::CMessageQueue* self, void*, std::uint32_t* quitCode) {
    MSG message;
    const std::uint32_t window = reinterpret_cast<const std::uint32_t*>(self)[1];
    const int result = g_importGetMessageA.get()(&message, PointerAt<void>(window), 0, 0);
    if (result == -1) {
        ThrowLastError(texts::kVerifyGetMessage, kLineGetMessage);
    }
    if (result == 0) {
        if (quitCode != nullptr) {
            *quitCode = static_cast<std::uint32_t>(message.wParam);
        }
        return 1;
    }
    g_importTranslateMessage.get()(&message);
    if (message.hwnd == nullptr) {
        const auto* vtable = *reinterpret_cast<const std::uint32_t* const*>(self);
        reinterpret_cast<Member3Fn>(vtable[kSlotThreadMessage])(self, nullptr, message.message,
                                                                static_cast<std::uint32_t>(message.wParam),
                                                                static_cast<std::uint32_t>(message.lParam));
    }
    g_importDispatchMessageA.get()(&message);
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// On a buffer: the imports are scripted fakes (patched import slots) that
// log their arguments and draw results from a seeded Rng (failures make the
// original and ours throw, caught with CatchGameException); the timer's
// function pointers (+0x20..+0x2c) are fakes too; the CWaitable / CEvent
// constructors, ~CWin32Waitable and the virtual calls are recording stubs.
// Compared: EAX, the buffer, the log, the stub calls and the exception.

namespace {

struct Script {
    test::Rng rng{1};
    std::vector<std::uint32_t> log;
};
Script* g_script = nullptr;

std::uint32_t Draw(std::uint32_t failOneIn, std::uint32_t failValue) {
    const std::uint32_t r = g_script->rng.Next32();
    return (r % failOneIn == 0) ? failValue : (r | 1);
}

void* __stdcall FakeGetModuleHandle(const char* name) {
    g_script->log.insert(g_script->log.end(), {0x6d0u, name != nullptr ? static_cast<std::uint32_t>(name[0]) : 0u});
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(Draw(8, 0)));
}
void* __stdcall FakeGetProcAddress(void* module, const char* name) {
    g_script->log.insert(g_script->log.end(), {0x9a0u, AddressOf(module), static_cast<std::uint32_t>(name[0]),
                                               static_cast<std::uint32_t>(std::strlen(name))});
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(Draw(2, 0)));
}
std::uint32_t __stdcall FakeTimeBeginPeriod(std::uint32_t period) {
    g_script->log.insert(g_script->log.end(), {0xb9u, period});
    return g_script->rng.Next32() % 8 == 0 ? 97u : 0u;
}
std::uint32_t __stdcall FakeTimeEndPeriod(std::uint32_t period) {
    g_script->log.insert(g_script->log.end(), {0xe9u, period});
    return g_script->rng.Next32() % 8 == 0 ? 97u : 0u;
}
std::uint32_t __stdcall FakeTimeSetEvent(std::uint32_t delay, std::uint32_t resolution, void* proc,
                                         std::uint32_t user, std::uint32_t flags) {
    g_script->log.insert(g_script->log.end(), {0x5e7u, delay, resolution, AddressOf(proc), user != 0, flags});
    return Draw(6, 0);
}
std::uint32_t __stdcall FakeTimeKillEvent(std::uint32_t id) {
    g_script->log.insert(g_script->log.end(), {0x4c1u, id});
    return g_script->rng.Next32() % 6 == 0 ? 96u : 0u;
}
std::uint32_t __stdcall FakeGetLastError() {
    g_script->log.push_back(0x1a57u);
    return 5;
}
int __stdcall FakeGetMessage(void* message, void* window, std::uint32_t first, std::uint32_t last) {
    g_script->log.insert(g_script->log.end(), {0x6e7u, AddressOf(window), first, last});
    auto* msg = static_cast<MSG*>(message);
    msg->hwnd = g_script->rng.Chance(1, 2) ? nullptr : reinterpret_cast<HWND>(0x1234);
    msg->message = g_script->rng.Next32();
    msg->wParam = g_script->rng.Next32();
    msg->lParam = static_cast<LPARAM>(g_script->rng.Next32());
    const std::uint32_t r = g_script->rng.Below(8);
    return r == 0 ? -1 : (r == 1 ? 0 : static_cast<int>(r));
}
std::int32_t __stdcall FakeTranslate(const void* message) {
    const auto* msg = static_cast<const MSG*>(message);
    g_script->log.insert(g_script->log.end(), {0x7a5u, AddressOf(msg->hwnd), msg->message});
    return 1;
}
std::int32_t __stdcall FakeDispatch(const void* message) {
    const auto* msg = static_cast<const MSG*>(message);
    g_script->log.insert(g_script->log.end(), {0xd15u, AddressOf(msg->hwnd), msg->message,
                                               static_cast<std::uint32_t>(msg->wParam)});
    return 1;
}
std::uint32_t __stdcall FakeSetWaitable(std::uint32_t handle, const std::int64_t* due, std::uint32_t period,
                                        void* routine, void* argument, std::uint32_t resume) {
    const auto value = static_cast<std::uint64_t>(*due);
    g_script->log.insert(g_script->log.end(), {0x5e70u, handle, static_cast<std::uint32_t>(value),
                                               static_cast<std::uint32_t>(value >> 32), period, AddressOf(routine),
                                               AddressOf(argument), resume});
    return Draw(6, 0);
}
std::uint32_t __stdcall FakeCancelWaitable(std::uint32_t handle) {
    g_script->log.insert(g_script->log.end(), {0xca0u, handle});
    return Draw(6, 0);
}
std::uint32_t __fastcall FakeThreadMessage(void* self, void*, std::uint32_t message, std::uint32_t wParam,
                                           std::uint32_t lParam) {
    g_script->log.insert(g_script->log.end(), {0x7e0u, self != nullptr, message, wParam, lParam});
    return 0;
}
std::uint32_t __fastcall FakeEventDelete(void* self, void*, std::uint32_t flags) {
    g_script->log.insert(g_script->log.end(), {0xde1u, self != nullptr, flags});
    return 0;
}
const std::uintptr_t kFakeQueueVtable[3] = {0, 0, reinterpret_cast<std::uintptr_t>(&FakeThreadMessage)};
const std::uintptr_t kFakeEventVtable[1] = {reinterpret_cast<std::uintptr_t>(&FakeEventDelete)};

struct Outcome {
    std::uint32_t eax = 0;
    std::vector<std::uint8_t> image;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    test::CaughtException caught;
};

struct Functions {
    ConstructFn construct;
    DestroyFn destroy;
    StartFn start;
    StopFn stop;
    ProcessMessageFn process;
};

struct Case {
    std::uint32_t which = 0;
    std::uint64_t seed = 0;
    std::uint32_t a = 0;
    std::int64_t due = 0;
    std::uint32_t period = 0;
    bool quitSlot = true;
};

template <typename T>
void PatchImport(const GameGlobal<T>& slot, T fake) {
    test::PatchBytes(slot.address(), &fake, sizeof(fake));
}

std::uint32_t RunCase(const Case& c, const Functions& f, std::uint8_t* image) {
    auto* timer = reinterpret_cast<CTimer*>(image);
    std::uint32_t quit = 0x55aa55aa;
    switch (c.which) {
    case 0:
        return AddressOf(f.construct(timer, nullptr, c.a)) - AddressOf(image);
    case 1:
        return f.destroy(image + offsetof(CTimer, handle), nullptr);
    case 2:
        return f.start(timer, nullptr, &c.due, c.period, c.a);
    case 3:
        return f.stop(timer, nullptr);
    default: {
        const std::uint32_t r = f.process(reinterpret_cast<s3re::game::framework::CMessageQueue*>(image), nullptr, c.quitSlot ? &quit : nullptr);
        g_script->log.push_back(quit);
        return r;
    }
    }
}

// RunCase with the game's C++ exceptions caught (no objects to unwind here).
std::uint32_t RunGuarded(const Case& c, const Functions& f, std::uint8_t* image, test::CaughtException* caught) {
    __try {
        return RunCase(c, f, image);
    } __except (test::CatchGameException(GetExceptionInformation(), caught)) {
        return 0xdeadu;
    }
}

Outcome Run(const std::vector<std::uint8_t>& start, const Case& c, const Functions& f) {
    Outcome out;
    out.image = start;
    std::uint8_t* image = out.image.data();
    Script script;
    script.rng = test::Rng(c.seed);
    g_script = &script;
    auto* timer = reinterpret_cast<CTimer*>(image);
    std::uint8_t eventObject[0x14] = {};
    const std::uint32_t eventVtable = AddressOf(kFakeEventVtable);
    std::memcpy(eventObject + 4, &eventVtable, 4);
    if (c.which == 4) {
        const std::uint32_t vtable = AddressOf(kFakeQueueVtable);
        std::memcpy(image, &vtable, 4);
    } else if (c.which != 0) {
        if (timer->create_waitable_timer != 0) {
            timer->set_waitable_timer = AddressOf(reinterpret_cast<const void*>(&FakeSetWaitable));
            timer->cancel_waitable_timer = AddressOf(reinterpret_cast<const void*>(&FakeCancelWaitable));
        }
        if (timer->event != 0) {
            timer->event = AddressOf(eventObject);
        }
    }
    PatchImport(g_importGetModuleHandleA, &FakeGetModuleHandle);
    PatchImport(g_importGetProcAddress, &FakeGetProcAddress);
    PatchImport(g_importTimeBeginPeriod, &FakeTimeBeginPeriod);
    PatchImport(g_importTimeEndPeriod, &FakeTimeEndPeriod);
    PatchImport(g_importTimeSetEvent, &FakeTimeSetEvent);
    PatchImport(g_importTimeKillEvent, &FakeTimeKillEvent);
    PatchImport(g_importGetLastError, &FakeGetLastError);
    PatchImport(g_importGetMessageA, &FakeGetMessage);
    PatchImport(g_importTranslateMessage, &FakeTranslate);
    PatchImport(g_importDispatchMessageA, &FakeDispatch);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(image));
        stubs.Install<2, kWaitableConstruct>();
        stubs.Install<0, kWin32WaitableDestroy>();
        stubs.Install<0, kEventConstruct>([](CGameData*, std::uint32_t self, const std::uint32_t*) {
            return g_script->rng.Chance(1, 8) ? 0u : (self | 0x10000000u);
        });
        stubs.Install<0, kTimerStop>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x5709u; });
        out.eax = RunGuarded(c, f, image, &out.caught);
        out.calls = stubs.Take();
    }
    for (std::uintptr_t slot : {g_importDispatchMessageA.address(), g_importTranslateMessage.address(),
                                g_importGetMessageA.address(), g_importGetLastError.address(),
                                g_importTimeKillEvent.address(), g_importTimeSetEvent.address(),
                                g_importTimeEndPeriod.address(), g_importTimeBeginPeriod.address(),
                                g_importGetProcAddress.address(), g_importGetModuleHandleA.address()}) {
        test::UnpatchBytes(slot);
    }
    // Pointers that differ per run: the vtables and function pointers we set,
    // the event block (operator new's address).
    if (c.which == 0) {
        if (timer->event != 0) {
            timer->event = 1;
        }
    } else {
        if (timer->event == AddressOf(eventObject)) {
            timer->event = 2;
        }
    }
    if (c.which == 4) {
        std::memset(image, 0, 4);
    }
    for (test::StubCall& call : out.calls) {
        if (call.callee == kEventConstruct) {
            call.self = 0;  // the heap block
        }
    }
    out.log = std::move(script.log);
    g_script = nullptr;
    return out;
}

int Compare(test::Context& ctx, const Functions& f, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        std::vector<std::uint8_t> start(sizeof(CTimer));
        rng.Fill(start.data(), start.size());
        auto* timer = reinterpret_cast<CTimer*>(start.data());
        Case c;
        c.which = rng.Below(5);
        c.seed = rng.Next64();
        c.a = rng.Chance(1, 3) ? 0 : rng.Below(20);
        timer->create_waitable_timer = rng.Chance(1, 2) ? 0 : 1;
        timer->timer_id = rng.Chance(1, 3) ? 0 : rng.Next32();
        timer->event = rng.Chance(1, 3) ? 0 : 1;
        timer->resolution = rng.Chance(1, 3) ? 0 : rng.Below(16);
        const std::uint32_t ms = rng.Below(3000);
        switch (rng.Below(4)) {
        case 0:
            c.due = static_cast<std::int64_t>(ms) * 10000 + rng.Below(10000);
            break;
        case 1:
            c.due = -static_cast<std::int64_t>(rng.Next32());
            break;
        case 2:
            c.due = static_cast<std::int64_t>(rng.Next64());
            break;
        default:
            c.due = 0x7fffffffLL * 10000 - 1 + rng.Below(3);
            break;
        }
        c.period = rng.Chance(1, 2) ? 0 : (rng.Chance(2, 3) ? ms : rng.Next32());
        c.quitSlot = rng.Chance(3, 4);
        const Functions original{Original_Win32_CTimer_Construct, Original_Win32_CTimer_Destroy,
                                 Original_Win32_CTimer_Start, Original_Win32_CTimer_Stop,
                                 Original_Win32_CMessageQueue_ProcessMessage};
        const Outcome expected = Run(start, c, original);
        const Outcome actual = Run(start, c, f);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same = S3RE_EXPECT(expected.image == actual.image) && same;
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        same = S3RE_EXPECT(expected.calls == actual.calls) && same;
        same = S3RE_EXPECT(expected.caught == actual.caught) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: function %u", i, c.which);
            for (const auto* calls : {&expected.calls, &actual.calls}) {
                for (const test::StubCall& call : *calls) {
                    ctx.Fail(__FILE__, __LINE__, "    call %08x self %08x args %08x %08x", call.callee, call.self,
                             call.args[0], call.args[1]);
                }
                ctx.Fail(__FILE__, __LINE__, "    --");
            }
            for (const Outcome* o : {&expected, &actual}) {
                ctx.Fail(__FILE__, __LINE__, "    eax %08x threw %d vt %08x log %u", o->eax, o->caught.threw,
                         o->caught.vtable, static_cast<unsigned>(o->log.size()));
                for (std::uint32_t v : o->log) {
                    ctx.Fail(__FILE__, __LINE__, "      %08x", v);
                }
            }
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: the one-shot / periodic flags swapped.
std::uint32_t __fastcall WrongStart(CTimer* self, void* edx, const std::int64_t* due, std::uint32_t period,
                                    std::uint32_t resume) {
    if (self->create_waitable_timer == 0 && self->timer_id == 0 && *due / kHundredNsPerMs < kMaxDelay &&
        (period == 0 || period == static_cast<std::uint32_t>(*due / kHundredNsPerMs))) {
        const auto delay = static_cast<std::uint32_t>(*due / kHundredNsPerMs);
        const std::uint32_t flags = period != 0 ? kTimeOneShot : kTimePeriodic;
        self->timer_id =
            g_importTimeSetEvent.get()(delay, 0, reinterpret_cast<void*>(kTimeProc), AddressOf(self), flags);
        return self->timer_id;
    }
    return Win32_CTimer_Start(self, edx, due, period, resume);
}

// Wrong: thread messages aren't passed to the queue.
std::uint32_t __fastcall WrongProcess(void* self, void*, std::uint32_t* quitCode) {
    MSG message;
    const int result = g_importGetMessageA.get()(&message, PointerAt<void>(static_cast<std::uint32_t*>(self)[1]), 0, 0);
    if (result == -1) {
        ThrowLastError(texts::kVerifyGetMessage, kLineGetMessage);
    }
    if (result == 0) {
        if (quitCode != nullptr) {
            *quitCode = static_cast<std::uint32_t>(message.wParam);
        }
        return 1;
    }
    g_importTranslateMessage.get()(&message);
    g_importDispatchMessageA.get()(&message);
    return 0;
}

}  // namespace

S3RE_TEST(Win32Timer_MatchOriginal) {
    Compare(ctx,
            {&Win32_CTimer_Construct, &Win32_CTimer_Destroy, &Win32_CTimer_Start, &Win32_CTimer_Stop,
             &Win32_CMessageQueue_ProcessMessage},
            3000);
}

S3RE_TEST(Win32Timer_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe,
                        {&Win32_CTimer_Construct, &Win32_CTimer_Destroy, test::AnyFunction(&WrongStart), &Win32_CTimer_Stop,
                         test::AnyFunction(&WrongProcess)},
                        600) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

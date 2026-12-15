// CConsoleThread::Main (0x00404860, Dirk\Console.cpp; its body 0x404889 is
// the false start App_sub_404889, which Ghidra split off because Main's
// loop jumps back to it): thiscall, ECX = the thread + 0xd8 (its
// Win32::CThread part; vtable slot 5 of that part, reached through the
// thunk 0x40a7a0), no arguments, EAX = the exit code. The UI thread's
// loop: it feeds the mouse and pumps the window messages until WM_QUIT:
//
//   for (;;) {
//     if (window +0x54 ->Byte30 (0x4120d0, the window is active)) {
//       mouse +0x5c: slot 2 of the vtable at its +4 (-1, 0xff) (probably
//         the wait for its event);
//       try {                                             (EH state 0)
//         while (mouse->HasBufferedData() (0x5ba260)) {
//           n = mouse->ReadBufferedData(events, 2, 0) (0x5ba290);
//           for i < n: window->OnMouseData(&events[i]) (0x45ce10);
//           window->FlushMouseDelta() (0x45ce90);
//         }
//       } catch (DirectX::CDirectInputException* e) { HandleInputError }
//       window->FlushMouseDelta();
//       while (Win32::HasPendingMessage(queue) (0x60d9e0))
//         if (queue->ProcessMessage(&code) (0x60d740) == 1) {
//           window->ReleaseCursorClip() (0x45d2a0); PostQuitMessage(code);
//         }
//     } else {
//       if (DirectX::CApplication::IsActive(thread) (0x5b8c40))
//         try { while (mouse->HasBufferedData()) mouse->ReadBufferedData(events, 2, 0); }
//         catch (DirectX::CDirectInputException* e) { HandleInputError }  (states 4..7)
//       if (queue->ProcessMessage(&code) == 1) return code;
//     }
//   }
//
//   HandleInputError: e's code (GetMemberDword18 0x613900) 0x8007001E
//   (DIERR_INPUTLOST): e deleted (slot 0 with 1, when not null),
//   window->ReleaseCursorClip(); else (the code read again) 0x8007000C
//   (DIERR_NOTACQUIRED): e deleted, then try { mouse->DIAcquire()
//   (0x5b9f90) } catch (CDirectInputException* e2) { e2 deleted }; any
//   other code: rethrown.
//
// `queue` is the thread's virtual base Win32::CMessageQueue (the vbptr at
// the thread's +4, displacement entry [2]). The fields are re-read from
// the thread every time, as in the original. `events` is 16
// DIDEVICEOBJECTDATA entries of the original's frame (uninitialized; only
// 2 are ever asked for); `code` is uninitialized until ProcessMessage
// writes it (it does when it returns 1).
//
// The catches are SEH __except handlers (they run after the inner frames
// are unwound, as the original's catch blocks do). The rethrow raises the
// same pointer with the same throw info again (_CxxThrowException), which
// is what the original's `throw;` does.

#include "game/framework/console_thread_layout.h"
#include "game/globals.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "game/call.h"
#include "game/framework/main_window_layout.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // ../msvc6/crt_support.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::int32_t __fastcall DirectX_CDirectInputDevice_DIAcquire(void* self, void* /*edx*/);  // framework/directx_input.cpp
std::uint32_t __fastcall GetMemberDword18(void* self, void* /*edx*/);  // framework/win32_exception_copies.cpp
void __fastcall CSiedlerMainWindow_ReleaseCursorClip(CSiedlerMainWindowFields* self,
                                                     void*);  // framework/main_window_input.cpp
std::uint32_t __fastcall DirectX_CDIMouse_HasBufferedData(void* self, void* /*edx*/);  // framework/directx_input.cpp
std::uint32_t __fastcall DirectX_CDIMouse_ReadBufferedData(void* self, void* /*edx*/, void* data, std::uint32_t count,
                                                           std::uint32_t flags);  // framework/directx_input.cpp
void __fastcall CSiedlerMainWindow_OnMouseData(CSiedlerMainWindowFields* self, void*,
                                               const std::uint32_t* data);                  // framework/main_window.cpp
void __fastcall CSiedlerMainWindow_FlushMouseDelta(CSiedlerMainWindowFields* self, void*);  // framework/main_window.cpp
std::uint32_t __fastcall GameConfig_HasDirectDraw(const GameConfig* self, void*);  // framework/game_config_fields.cpp
std::uint32_t __cdecl Win32_HasPendingMessage();                                   // framework/win32_synchronize.cpp
std::uint32_t __fastcall Win32_CMessageQueue_ProcessMessage(void* self, void*,
                                                            std::uint32_t* quitCode);  // framework/win32_timer.cpp
std::uint32_t __fastcall DirectX_CApplication_IsActive(void* self, void* /*edx*/);  // framework/directx_com_start.cpp

namespace {

constexpr std::uint32_t kMainPart = 0xd8;  // Main's ECX: the thread + 0xd8

constexpr std::uintptr_t kWindowActive = 0x004120d0;       // GameConfig::HasDirectDraw (folded: the byte +0x30)
constexpr std::uintptr_t kHasBufferedData = 0x005ba260;    // DirectX::CDIMouse::HasBufferedData
constexpr std::uintptr_t kReadBufferedData = 0x005ba290;   // DirectX::CDIMouse::ReadBufferedData
constexpr std::uintptr_t kOnMouseData = 0x0045ce10;        // CSiedlerMainWindow::OnMouseData
constexpr std::uintptr_t kFlushMouseDelta = 0x0045ce90;    // CSiedlerMainWindow::FlushMouseDelta
constexpr std::uintptr_t kReleaseCursorClip = 0x0045d2a0;  // CSiedlerMainWindow::ReleaseCursorClip
constexpr std::uintptr_t kDIAcquire = 0x005b9f90;          // DirectX::CDirectInputDevice::DIAcquire
constexpr std::uintptr_t kIsActive = 0x005b8c40;           // DirectX::CApplication::IsActive
constexpr std::uintptr_t kHasPendingMessage = 0x0060d9e0;  // Win32::HasPendingMessage
constexpr std::uintptr_t kProcessMessage = 0x0060d740;     // Win32::CMessageQueue::ProcessMessage
constexpr std::uintptr_t kExceptionCode = 0x00613900;      // GetMemberDword18 (the exception's HRESULT)
constexpr std::uintptr_t kCxxThrowException = 0x0061f027;

constexpr std::uint32_t kInputLost = 0x8007001Eu;    // DIERR_INPUTLOST
constexpr std::uint32_t kNotAcquired = 0x8007000Cu;  // DIERR_NOTACQUIRED
constexpr std::uint32_t kQuitMessage = 1;            // ProcessMessage: WM_QUIT was read
constexpr std::uint32_t kEventsAsked = 2;            // events read per call
constexpr std::size_t kEventSlots = 16;              // the original's buffer
constexpr std::uint32_t kSlotMouseWait = 8;          // the mouse's +4 subobject: slot 2 (byte offset)
constexpr std::uint32_t kWaitForever = 0xffffffffu;
constexpr std::uint32_t kWaitArgument = 0xff;

constexpr char kCDirectInputExceptionPointerName[] = ".PAVCDirectInputException@DirectX@@";

// DIDEVICEOBJECTDATA (DirectX 3..7).
struct MouseEvent {
    std::uint32_t words[4];
};
static_assert(sizeof(MouseEvent) == 16);

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
void* Ptr(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }

template <typename Target, typename... Args>
std::uint32_t CallThis(Target address, std::uint32_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uint32_t, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

ConsoleThreadFields* ThreadOf(void* part) {
    return reinterpret_cast<ConsoleThreadFields*>(static_cast<std::uint8_t*>(part) - kMainPart);
}

// The virtual base Win32::CMessageQueue: the vbptr at the thread's +4,
// its entry [2] the displacement from there.
std::uint32_t QueueOf(ConsoleThreadFields* thread) {
    const std::uint32_t vbptrAt = Word(thread) + 4;
    const auto* vbtable = static_cast<const std::int32_t*>(Ptr(*static_cast<const std::uint32_t*>(Ptr(vbptrAt))));
    return vbptrAt + static_cast<std::uint32_t>(vbtable[2]);
}

bool AlOf(std::uint32_t eax) { return (eax & 0xff) != 0; }

// A caught CDirectInputException*: the adjusted pointer for the handler,
// and the thrown pointer and throw info for the rethrow.
struct CaughtInput {
    void* object = nullptr;
    void* thrown = nullptr;
    std::uintptr_t info = 0;
};

int CatchInputException(const EXCEPTION_RECORD* record, CaughtInput* caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(record, type_descriptor::kCDirectInputExceptionPointer,
                                                             kCDirectInputExceptionPointerName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    caught->object = match.object;
    caught->thrown = *reinterpret_cast<void* const*>(record->ExceptionInformation[1]);
    caught->info = record->ExceptionInformation[2];
    return EXCEPTION_EXECUTE_HANDLER;
}

[[noreturn]] void Rethrow(const CaughtInput& caught) {
    using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
    void* thrown = caught.thrown;
    S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(&thrown,
                                                                            reinterpret_cast<const void*>(caught.info));
    __assume(0);
}

// 0x40495b..0x404982 (and 0x404a9c..): the mouse acquired again; its own
// CDirectInputException is deleted and forgotten.
void TryAcquire(ConsoleThreadFields* thread) {
    CaughtInput caught;
    __try {
        CallThis(S3RE_CALL(kDIAcquire, DirectX_CDirectInputDevice_DIAcquire), thread->mouse);
    } __except (CatchInputException(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught.object);
    }
}

// The catch blocks 0x404909 / 0x404a4e.
void HandleInputError(ConsoleThreadFields* thread, const CaughtInput& caught) {
    const std::uint32_t self = Word(caught.object);
    if (CallThis(S3RE_CALL(kExceptionCode, GetMemberDword18), self) == kInputLost) {
        msvc6::DeleteCaughtException(caught.object);
        CallThis(S3RE_CALL(kReleaseCursorClip, CSiedlerMainWindow_ReleaseCursorClip), thread->main_window);
        return;
    }
    if (CallThis(S3RE_CALL(kExceptionCode, GetMemberDword18), self) == kNotAcquired) {
        msvc6::DeleteCaughtException(caught.object);
        TryAcquire(thread);
        return;
    }
    Rethrow(caught);
}

// 0x4048b6..0x404907: the buffered mouse events to the window.
void FeedMouseEvents(ConsoleThreadFields* thread, MouseEvent* events) {
    while (AlOf(CallThis(S3RE_CALL(kHasBufferedData, DirectX_CDIMouse_HasBufferedData), thread->mouse))) {
        const std::int32_t count =
            static_cast<std::int32_t>(CallThis(S3RE_CALL(kReadBufferedData, DirectX_CDIMouse_ReadBufferedData),
                                               thread->mouse, Word(events), kEventsAsked, 0));
        for (std::int32_t i = 0; i < count; ++i) {
            CallThis(S3RE_CALL(kOnMouseData, CSiedlerMainWindow_OnMouseData), thread->main_window, Word(&events[i]));
        }
        CallThis(S3RE_CALL(kFlushMouseDelta, CSiedlerMainWindow_FlushMouseDelta), thread->main_window);
    }
}

// 0x404a29..0x404a4c: the buffered mouse events read and dropped (the
// window is not active).
void DropMouseEvents(ConsoleThreadFields* thread, MouseEvent* events) {
    while (AlOf(CallThis(S3RE_CALL(kHasBufferedData, DirectX_CDIMouse_HasBufferedData), thread->mouse))) {
        CallThis(S3RE_CALL(kReadBufferedData, DirectX_CDIMouse_ReadBufferedData), thread->mouse, Word(events),
                 kEventsAsked, 0);
    }
}

void GuardedMouseEvents(ConsoleThreadFields* thread, MouseEvent* events, bool feed) {
    CaughtInput caught;
    __try {
        if (feed) {
            FeedMouseEvents(thread, events);
        } else {
            DropMouseEvents(thread, events);
        }
    } __except (CatchInputException(GetExceptionInformation()->ExceptionRecord, &caught)) {
        HandleInputError(thread, caught);
    }
}

// 0x40489c..0x4048ac: slot 2 of the vtable at the mouse's +4.
void WaitForMouse(ConsoleThreadFields* thread) {
    const std::uint32_t waitable = thread->mouse + 4;
    const std::uint32_t vtable = *static_cast<const std::uint32_t*>(Ptr(waitable));
    const std::uintptr_t slot = *static_cast<const std::uint32_t*>(Ptr(vtable + kSlotMouseWait));
    CallThis(slot, waitable, kWaitForever, kWaitArgument);
}

}  // namespace

// Purpose: The main (UI) thread's loop: while the game window is active it
// passes the buffered DirectInput mouse events to the window and handles
// the window messages; otherwise it empties the mouse buffer and waits for
// the next message. Returns the WM_QUIT exit code.
std::uint32_t __fastcall CConsoleThread_Main(void* part, void*) {
    ConsoleThreadFields* const thread = ThreadOf(part);
    MouseEvent events[kEventSlots];  // uninitialized, as in the original
    std::uint32_t code;              // written by ProcessMessage when it returns 1
    for (;;) {
        if (AlOf(CallThis(S3RE_CALL(kWindowActive, GameConfig_HasDirectDraw), thread->main_window))) {
            WaitForMouse(thread);
            GuardedMouseEvents(thread, events, true);
            CallThis(S3RE_CALL(kFlushMouseDelta, CSiedlerMainWindow_FlushMouseDelta), thread->main_window);
            while (AlOf(CallThis(S3RE_CALL(kHasPendingMessage, Win32_HasPendingMessage), QueueOf(thread)))) {
                if (CallThis(S3RE_CALL(kProcessMessage, Win32_CMessageQueue_ProcessMessage), QueueOf(thread),
                             Word(&code)) == kQuitMessage) {
                    CallThis(S3RE_CALL(kReleaseCursorClip, CSiedlerMainWindow_ReleaseCursorClip), thread->main_window);
                    g_importPostQuitMessage.get()(static_cast<std::int32_t>(code));
                }
            }
            continue;
        }
        if (AlOf(CallThis(S3RE_CALL(kIsActive, DirectX_CApplication_IsActive), Word(thread)))) {
            GuardedMouseEvents(thread, events, false);
        }
        if (CallThis(S3RE_CALL(kProcessMessage, Win32_CMessageQueue_ProcessMessage), QueueOf(thread), Word(&code)) ==
            kQuitMessage) {
            return code;
        }
    }
}

using MainFn = std::uint32_t(__fastcall*)(void* part, void* edx);
S3RE_HOOK(0x00404860, CConsoleThread_Main, MainFn, Original_CConsoleThread_Main, CConsoleThread_Main);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: every callee is a recording fake (ScopedJump; PostQuitMessage
// through its import slot); answers come from the case's seed and the
// call's index, so both versions see the same world as long as they make
// the same calls. After kCallLimit calls the fakes steer the loop to its
// end (window inactive, a WM_QUIT). One or two calls per case may throw a
// CDirectInputException* (codes INPUTLOST, NOTACQUIRED or another, which
// is rethrown) or a Win32::CHResult* (passes through); the exceptions are
// scene objects whose vtable records slot 0 (the delete). Compared: the
// call log (with the 16 bytes of every event passed to the window), the
// scene, EAX and what was thrown.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThreadOffset = 0x200;
constexpr std::size_t kVbTableOffset = 0x1000;
constexpr std::size_t kWindowOffset = 0x1100;
constexpr std::size_t kMouseOffset = 0x1200;
constexpr std::size_t kExceptionOffset = 0x1300;  // the thrown objects (0x40 bytes each)
constexpr std::uint32_t kCallLimit = 300;

struct MainCase {
    std::uint32_t seed = 0;
    std::uint32_t throwAt[2] = {};    // call indexes that throw (0: none)
    std::uint32_t throwCode[2] = {};  // the HRESULT at the exception's +0x18
    bool foreign[2] = {};             // a Win32::CHResult* instead
};
MainCase g_mainCase;
std::uint32_t g_mainCalls = 0;

std::uint32_t MainHash(std::uint32_t k) {
    std::uint32_t h = g_mainCase.seed ^ (k * 0x9E3779B9u);
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}

void ThrowFromFake(int which) {
    using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
    const std::size_t at = kExceptionOffset + 0x40 * static_cast<std::size_t>(which);
    scene::Put32(at, scene::ThisVtableAddress());
    scene::Put32(at + 0x18, g_mainCase.throwCode[which]);
    void* thrown = scene::ScenePtr(at);
    const std::uintptr_t info =
        g_mainCase.foreign[which] ? throw_info::kCHResultPointer : throw_info::kDirectInputException;
    S3RE_CALL_AS(kCxxThrowException, msvc6::Crt_CxxThrowException, ThrowFn)(&thrown, reinterpret_cast<const void*>(info));
}

bool Limited() { return g_mainCalls >= kCallLimit; }

// Logs the call, maybe throws; returns the call's hash.
std::uint32_t MainStep(std::initializer_list<std::uint32_t> words) {
    const std::uint32_t index = ++g_mainCalls;
    scene::Log({0xca110000u | index});
    scene::Log(words);
    for (int which = 0; which < 2; ++which) {
        if (index == g_mainCase.throwAt[which]) {
            ThrowFromFake(which);
        }
    }
    return MainHash(index);
}

std::uint32_t N(void* p) { return scene::Norm(Word(p)); }

std::uint32_t __fastcall FakeWindowActive(void* self, void*) {
    const std::uint32_t h = MainStep({1, N(self)});
    return Limited() ? (h & 0xffffff00u) : (h % 3 != 0 ? (h | 1) : (h & 0xffffff00u));
}
std::uint32_t __fastcall FakeHasBufferedData(void* self, void*) {
    const std::uint32_t h = MainStep({2, N(self)});
    return Limited() ? 0 : (h % 3 == 0 ? 1 : 0);
}
std::uint32_t __fastcall FakeReadBufferedData(void* self, void*, MouseEvent* events, std::uint32_t count,
                                             std::uint32_t flags) {
    const std::uint32_t h = MainStep({3, N(self), N(events), count, flags});
    const std::uint32_t n = h % 3;
    for (std::uint32_t i = 0; i < n; ++i) {
        for (std::uint32_t w = 0; w < 4; ++w) {
            events[i].words[w] = MainHash(h + i * 4 + w);
        }
    }
    return n;
}
std::uint32_t __fastcall FakeOnMouseData(void* self, void*, const MouseEvent* event) {
    const std::uint32_t h = MainStep(
        {4, N(self), event->words[0], event->words[1], event->words[2], event->words[3]});
    return h;
}
std::uint32_t __fastcall FakeFlushMouseDelta(void* self, void*) { return MainStep({5, N(self)}); }
std::uint32_t __fastcall FakeReleaseCursorClip(void* self, void*) { return MainStep({6, N(self)}); }
std::uint32_t __fastcall FakeDIAcquire(void* self, void*) { return MainStep({7, N(self)}); }
std::uint32_t __fastcall FakeIsActive(void* self, void*) {
    const std::uint32_t h = MainStep({8, N(self)});
    return Limited() ? (h & 0xffffff00u) : (h % 2 == 0 ? 1 : 0);
}
std::uint32_t __fastcall FakeHasPendingMessage(void* self, void*) {
    const std::uint32_t h = MainStep({9, N(self)});
    return Limited() ? 0 : (h % 3 != 0 ? 1 : 0);
}
std::uint32_t __fastcall FakeProcessMessage(void* self, void*, std::uint32_t* code) {
    const std::uint32_t h = MainStep({10, N(self)});
    if (Limited() || h % 5 == 0) {
        *code = h >> 8;
        return kQuitMessage;
    }
    return h % 7 == 0 ? 2 : 0;
}
void __stdcall FakePostQuitMessage(std::int32_t code) { MainStep({11, static_cast<std::uint32_t>(code)}); }

void SetPostQuitImport(PostQuitMessageImport value) {
    DWORD old = 0;
    VirtualProtect(&g_importPostQuitMessage, sizeof(value), PAGE_READWRITE, &old);
    g_importPostQuitMessage.get() = value;
    VirtualProtect(&g_importPostQuitMessage, sizeof(value), old, &old);
}

void MainCompare(test::Context& ctx, MainFn ours, int cases) {
    test::ScopedJump j1(kWindowActive, reinterpret_cast<const void*>(&FakeWindowActive));
    test::ScopedJump j2(kHasBufferedData, reinterpret_cast<const void*>(&FakeHasBufferedData));
    test::ScopedJump j3(kReadBufferedData, reinterpret_cast<const void*>(&FakeReadBufferedData));
    test::ScopedJump j4(kOnMouseData, reinterpret_cast<const void*>(&FakeOnMouseData));
    test::ScopedJump j5(kFlushMouseDelta, reinterpret_cast<const void*>(&FakeFlushMouseDelta));
    test::ScopedJump j6(kReleaseCursorClip, reinterpret_cast<const void*>(&FakeReleaseCursorClip));
    test::ScopedJump j7(kDIAcquire, reinterpret_cast<const void*>(&FakeDIAcquire));
    test::ScopedJump j8(kIsActive, reinterpret_cast<const void*>(&FakeIsActive));
    test::ScopedJump j9(kHasPendingMessage, reinterpret_cast<const void*>(&FakeHasPendingMessage));
    test::ScopedJump j10(kProcessMessage, reinterpret_cast<const void*>(&FakeProcessMessage));
    const PostQuitMessageImport savedPostQuit = g_importPostQuitMessage.get();
    SetPostQuitImport(&FakePostQuitMessage);
    scene::ThisSlot(0, 1);               // the exceptions' deleting destructor (flags)
    scene::ThisSlot(kSlotMouseWait, 2);  // the mouse's wait
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        const std::int32_t displacement = 0x20 + 4 * static_cast<std::int32_t>(fill.Below(64));
        scene::Put32(kThreadOffset + 4, scene::SceneAt(kVbTableOffset));
        scene::Put32(kVbTableOffset + 8, static_cast<std::uint32_t>(displacement));
        scene::Put32(kThreadOffset + 0x54, scene::SceneAt(kWindowOffset));
        scene::Put32(kThreadOffset + 0x5c, scene::SceneAt(kMouseOffset));
        scene::Put32(kMouseOffset + 4, scene::ThisVtableAddress());
        std::memcpy(initial, s, sizeof(initial));
        g_mainCase.seed = fill.Next32();
        for (int which = 0; which < 2; ++which) {
            g_mainCase.throwAt[which] = fill.Chance(2, 3) ? 1 + fill.Below(120) : 0;
            static const std::uint32_t kCodes[] = {kInputLost, kNotAcquired, kInputLost, kNotAcquired, 0x80004005u};
            g_mainCase.throwCode[which] = kCodes[fill.Below(5)];
            g_mainCase.foreign[which] = fill.Chance(1, 10);
        }
        void* const part = scene::ScenePtr(kThreadOffset + kMainPart);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const scene::Result a = scene::Run(initial, options, [&] {
            g_mainCalls = 0;
            return Original_CConsoleThread_Main(part, nullptr);
        });
        const scene::Result b = scene::Run(initial, options, [&] {
            g_mainCalls = 0;
            return ours(part, nullptr);
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "CConsoleThread_Main", i)) {
            break;
        }
    }
    SetPostQuitImport(savedPostQuit);
}

// Wrong: a lost input does not release the cursor clip.
std::uint32_t __fastcall WrongMain(void* part, void* edx) {
    const std::uint32_t saved = g_mainCase.throwCode[0];
    if (g_mainCase.throwCode[0] == kInputLost && g_mainCase.throwAt[0] != 0 && !g_mainCase.foreign[0]) {
        g_mainCase.throwCode[0] = kNotAcquired;
    }
    const std::uint32_t result = CConsoleThread_Main(part, edx);
    g_mainCase.throwCode[0] = saved;
    return result;
}

}  // namespace

S3RE_TEST(ConsoleMainLoop_MatchOriginal) {
    MainCompare(ctx, &CConsoleThread_Main, 1500);
}

S3RE_TEST(ConsoleMainLoop_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    MainCompare(probe, &WrongMain, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

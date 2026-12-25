// Framework functions that only return a constant, a global or nothing
// (final round s3, 2026-12-09). Each body is 1..8 bytes followed by nop
// padding, which Detours uses (CLAUDE.md "Detours and tiny functions").
//
// Win32::CMessageQueue::vf02 (0x0041abd0): ret 0Ch: an empty virtual
//   function with three arguments (slot 2 of the message queue part).
// GetApp (0x0053ba50): mov eax, [0x7e9168]; ret: the application object
//   g_app (ExecuteCommands calls it by address for network message 4).
// DirectX::CGameMainWindow::OnEraseBackground (0x005b5de0; window slot 7,
//   WM_ERASEBKGND per WindowProc 0x5b5ea0): mov eax, 1; ret 8: never erases.
// Win32::CThread::IsMessagedThread (0x00610310; slot 3): xor eax, eax; ret.
// Win32::CMessagedThread::IsMessagedThread (0x00466200; was Menu_sub_466200):
//   mov eax, 1; ret: the same slot of the threads with a message queue,
//   reached by tail jumps from the thunks 0x40a789, 0x4661f9, 0x5b86e6,
//   0x5b87c6, 0x5b9096, 0x5e1646, 0x6101d3. HandleUnhandledException asks
//   it before posting message 0x600 to a thread.

#include "common/word_size.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/not_in_64bit.h"
#include "test/difftest.h"
#include "test/raw_call.h"

#include <cstdint>

namespace s3re::game {

// The bodies are the originals' instructions, written naked (fix wip/l3,
// 2026-12-09): an `xor eax, eax` sets the flags, a `mov` or bare `ret`
// leaves them and every register it doesn't name as they were, and so do
// these; a C++ body would not (and callers may compute with what is left).

// Purpose: An empty virtual function of the message queue classes (three
// arguments, nothing done).
#if S3RE_64BIT()
void CMessageQueue_vf02() {}
#else
__declspec(naked) void CMessageQueue_vf02() {
    __asm ret 0x0c
}
#endif

// The address of g_app, for GetApp's `mov eax, [g_app]`.
#if !S3RE_64BIT()
extern "C" const std::uintptr_t s3re_GetApp_Slot = g_app.address();
#endif

// Purpose: Gives the application object (the console thread).
#if S3RE_64BIT()
void GetApp() {
    msvc6::NotIn64Bit("GetApp");
}
#else
__declspec(naked) void GetApp() {
    __asm {
        mov eax, s3re_GetApp_Slot
        mov eax, [eax]
        ret
    }
}
#endif

// Purpose: The game window's answer to WM_ERASEBKGND: 1, the background is
// never erased (the game draws the whole window itself).
#if S3RE_64BIT()
void CGameMainWindow_OnEraseBackground() {
    msvc6::NotIn64Bit("CGameMainWindow_OnEraseBackground");
}
#else
__declspec(naked) void CGameMainWindow_OnEraseBackground() {
    __asm {
        mov eax, 1
        ret 8
    }
}
#endif

// Purpose: Whether a thread has a message queue that unhandled exceptions
// can be reported to: plain threads don't.
#if S3RE_64BIT()
void CThread_IsMessagedThread() {
    msvc6::NotIn64Bit("CThread_IsMessagedThread");
}
#else
__declspec(naked) void CThread_IsMessagedThread() {
    __asm {
        xor eax, eax
        ret
    }
}
#endif

// Purpose: Whether a thread has a message queue: the messaged threads (the
// application and the game's own threads) do.
#if S3RE_64BIT()
void CMessagedThread_IsMessagedThread() {
    msvc6::NotIn64Bit("CMessagedThread_IsMessagedThread");
}
#else
__declspec(naked) void CMessagedThread_IsMessagedThread() {
    __asm {
        mov eax, 1
        ret
    }
}
#endif

// The same functions as CThread's slots. Main and OnExit are folded into the
// "return 0" above and an empty function (0x428720); every game thread has its own.
std::uint32_t framework::CThread::IsMessagedThread() { return 0; }
std::uint32_t framework::CMessagedThread::IsMessagedThread() { return 1; }
std::uint32_t framework::CThread::Main() { return 0; }
void framework::CThread::OnExit() {}

using NakedFn = void (*)();

S3RE_HOOK_NAKED(0x0041abd0, CMessageQueue_vf02, NakedFn, Original_CMessageQueue_vf02, CMessageQueue_vf02);
S3RE_HOOK_NAKED(0x0053ba50, GetApp, NakedFn, Original_GetApp, GetApp);
S3RE_HOOK_NAKED(0x005b5de0, CGameMainWindow_OnEraseBackground, NakedFn,
                Original_CGameMainWindow_OnEraseBackground, CGameMainWindow_OnEraseBackground);
S3RE_HOOK_NAKED(0x00610310, CThread_IsMessagedThread, NakedFn, Original_CThread_IsMessagedThread,
                CThread_IsMessagedThread);
S3RE_HOOK_NAKED(0x00466200, CMessagedThread_IsMessagedThread, NakedFn, Original_CMessagedThread_IsMessagedThread,
                CMessagedThread_IsMessagedThread);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/raw_call.h): random ECX, EDX, EAX, flags and stack
// arguments; EAX, ECX, EDX, the flags and the bytes popped compared.
// ---------------------------------------------------------------------------

namespace {

template <typename Fn>
const void* const* OriginalOf(Fn* original) {
    return reinterpret_cast<const void* const*>(original);
}

template <typename Fn>
const void* Ours(Fn function) {
    return reinterpret_cast<const void*>(function);
}

// Runs the table; GetApp once with g_app null and once with an address.
void CompareFrameworkConstants(test::Context& ctx, const void* getApp, const void* isMessagedThread) {
    const test::TinyFunction functions[] = {
        {"CMessageQueue_vf02", OriginalOf(&Original_CMessageQueue_vf02), Ours(&CMessageQueue_vf02), 3},
        {"GetApp", OriginalOf(&Original_GetApp), getApp, 0},
        {"CGameMainWindow_OnEraseBackground", OriginalOf(&Original_CGameMainWindow_OnEraseBackground),
         Ours(&CGameMainWindow_OnEraseBackground), 2},
        {"CThread_IsMessagedThread", OriginalOf(&Original_CThread_IsMessagedThread), Ours(&CThread_IsMessagedThread),
         0},
        {"CMessagedThread_IsMessagedThread", OriginalOf(&Original_CMessagedThread_IsMessagedThread),
         isMessagedThread, 0},
    };
    framework::CApplication* const saved = g_app.get();
    std::uint8_t object = 0;
    framework::CApplication* const objectApp = test::AnyPointer(&object);
    for (framework::CApplication* app : {saved, static_cast<framework::CApplication*>(nullptr), objectApp}) {
        g_app.get() = app;
        test::CompareTinyFunctions(ctx, functions);
    }
    g_app.get() = saved;
}

// Wrong: the application pointer's address instead of its value.
__declspec(naked) void WrongGetApp() {
    __asm {
        mov eax, s3re_GetApp_Slot
        ret
    }
}

// Wrong: EAX = 0 without the original's `xor` (the flags stay as they were).
__declspec(naked) void WrongMovZero() {
    __asm {
        mov eax, 0
        ret
    }
}

}  // namespace

S3RE_TEST(FrameworkConstantSlots_MatchOriginal) {
    CompareFrameworkConstants(ctx, Ours(&GetApp), Ours(&CMessagedThread_IsMessagedThread));
}

S3RE_TEST(FrameworkConstantSlots_ComparisonDetectsWrongImplementation) {
    test::Context getApp(ctx.name(), 1, /*quiet=*/true);
    CompareFrameworkConstants(getApp, Ours(&WrongGetApp), Ours(&CMessagedThread_IsMessagedThread));
    S3RE_EXPECT(getApp.failures() > 0);
    test::Context constant(ctx.name(), 2, /*quiet=*/true);
    CompareFrameworkConstants(constant, Ours(&GetApp), Ours(&CThread_IsMessagedThread));
    S3RE_EXPECT(constant.failures() > 0);
    // The comparison sees more than EAX: a body that clears all of EAX for
    // the original's `xor eax, eax` but leaves the flags (as `mov eax, 0`).
    test::Context flags(ctx.name(), 3, /*quiet=*/true);
    const test::TinyFunction movZero[] = {
        {"mov eax, 0", OriginalOf(&Original_CThread_IsMessagedThread), Ours(&WrongMovZero), 0}};
    test::CompareTinyFunctions(flags, movZero);
    S3RE_EXPECT(flags.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

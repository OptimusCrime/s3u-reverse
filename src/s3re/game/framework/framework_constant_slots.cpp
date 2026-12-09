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

#include "game/globals.h"
#include "hooks.h"
#include "test/difftest.h"
#include "test/raw_call.h"

#include <cstdint>

namespace s3re::game {

// Purpose: An empty virtual function of the message queue classes (three
// arguments, nothing done).
void __fastcall CMessageQueue_vf02(void* /*self*/, void* /*edx*/, std::uint32_t, std::uint32_t, std::uint32_t) {}

// Purpose: Gives the application object (the console thread).
std::uint8_t* __cdecl GetApp() {
    return g_app;
}

// Purpose: The game window's answer to WM_ERASEBKGND: 1, the background is
// never erased (the game draws the whole window itself).
std::uint32_t __fastcall CGameMainWindow_OnEraseBackground(void* /*self*/, void* /*edx*/, std::uint32_t /*wParam*/,
                                                           std::uint32_t /*lParam*/) {
    return 1;
}

// Purpose: Whether a thread has a message queue that unhandled exceptions
// can be reported to: plain threads don't.
std::uint32_t __fastcall CThread_IsMessagedThread(void* /*self*/, void* /*edx*/) {
    return 0;
}

// Purpose: Whether a thread has a message queue: the messaged threads (the
// application and the game's own threads) do.
std::uint32_t __fastcall CMessagedThread_IsMessagedThread(void* /*self*/, void* /*edx*/) {
    return 1;
}

using NoOp3Fn = void(__fastcall*)(void* self, void* edx, std::uint32_t, std::uint32_t, std::uint32_t);
using GetAppFn = std::uint8_t*(__cdecl*)();
using EraseBackgroundFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t wParam,
                                                     std::uint32_t lParam);
using IsMessagedThreadFn = std::uint32_t(__fastcall*)(void* self, void* edx);

S3RE_HOOK(0x0041abd0, CMessageQueue_vf02, NoOp3Fn, Original_CMessageQueue_vf02, CMessageQueue_vf02);
S3RE_HOOK(0x0053ba50, GetApp, GetAppFn, Original_GetApp, GetApp);
S3RE_HOOK(0x005b5de0, CGameMainWindow_OnEraseBackground, EraseBackgroundFn, Original_CGameMainWindow_OnEraseBackground,
          CGameMainWindow_OnEraseBackground);
S3RE_HOOK(0x00610310, CThread_IsMessagedThread, IsMessagedThreadFn, Original_CThread_IsMessagedThread,
          CThread_IsMessagedThread);
S3RE_HOOK(0x00466200, CMessagedThread_IsMessagedThread, IsMessagedThreadFn, Original_CMessagedThread_IsMessagedThread,
          CMessagedThread_IsMessagedThread);

// ---------------------------------------------------------------------------
// Tests (test/raw_call.h): random ECX, EDX, EAX and stack arguments; EAX and
// the bytes popped compared.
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
        {"CMessageQueue_vf02", OriginalOf(&Original_CMessageQueue_vf02), Ours(&CMessageQueue_vf02), 3, 0},
        {"GetApp", OriginalOf(&Original_GetApp), getApp, 0, 0xFFFFFFFFu},
        {"CGameMainWindow_OnEraseBackground", OriginalOf(&Original_CGameMainWindow_OnEraseBackground),
         Ours(&CGameMainWindow_OnEraseBackground), 2, 0xFFFFFFFFu},
        {"CThread_IsMessagedThread", OriginalOf(&Original_CThread_IsMessagedThread), Ours(&CThread_IsMessagedThread),
         0, 0xFFFFFFFFu},
        {"CMessagedThread_IsMessagedThread", OriginalOf(&Original_CMessagedThread_IsMessagedThread),
         isMessagedThread, 0, 0xFFFFFFFFu},
    };
    std::uint8_t* const saved = g_app;
    std::uint8_t object = 0;
    for (std::uint8_t* app : {saved, static_cast<std::uint8_t*>(nullptr), &object}) {
        g_app.get() = app;
        test::CompareTinyFunctions(ctx, functions);
    }
    g_app.get() = saved;
}

// Wrong: the application pointer's address instead of its value.
std::uint8_t* __cdecl WrongGetApp() {
    return reinterpret_cast<std::uint8_t*>(&g_app);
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
}

}  // namespace s3re::game

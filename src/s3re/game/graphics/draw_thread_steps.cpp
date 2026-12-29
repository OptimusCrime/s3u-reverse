// CDrawThread (Dirk\Draw.cpp; re/ui_classes.md, "CDrawThread"): the
// in-game draw thread, a DirectX::CGameDrawThread (directx_draw_thread.cpp)
// that takes the draw data the logic thread prepares and draws it with its
// CDrawer.
//
// Layout (the full object): the CGameDrawThread part (0x54 bytes; +0x44
// the drawer), then +0x54 the CDirectDraw the drawer is built on (passed to
// CGameDrawer's constructor), +0x58 the
// shared draw-data slot (exchanged with InterlockedExchange), +0x5c the
// thread's own draw data, +0x60 the waitable the logic thread signals
// (slot 0: Wait(timeout, flag)), +0x64 the "frame taken" event, +0x68 no
// drawer (a debug switch from byte 0x7a8008), +0x69 initialized, +0x6c the
// wParam of the start message, +0x70 the lobby flag.
//
// CDrawThread::CDrawThread (0x0042c2d0): CGameDrawThread's constructor
//   (0x5b6530), vtables 0x656ab0 / 0x656aa4, +0x54..+0x64 = 0, the bytes
//   +0x68 / +0x69 / +0x70 = 0, CGameThread's +0x29 = 1. EAX = this.
// CDrawThread::Setup (0x0042c350): (slot, producer, frameDone, drawerArg,
//   noDrawer, startWParam, lobby) ret 1Ch: stores them (+0x58, +0x60, +0x64,
//   +0x54, byte +0x68, +0x6c, byte +0x70). EAX: frameDone with its low byte
//   replaced by lobby's (the registers it moved through).
// CDrawThread::OnExit (0x0042c670): vtable slot 6: the own draw data (if
//   any) destroyed (0x405a50) and freed (game operator delete), +0x5c = 0,
//   then CGameDrawThread::OnExit (0x5b6670). EAX = its.
// CDrawThread::CreateDrawer (0x0042c6a0): vtable slot 12: a CDrawer
//   (operator new 0x5f700, CDrawer::CDrawer 0x42c820 (thread, +0x54, the
//   lobby byte: pushed as ECX after `mov cl`, so its upper bytes are what
//   operator new left in ECX; the constructor reads only the byte; ours
//   passes zeros)) into +0x44, 0 when new fails; when the constructor
//   throws, the block is freed (the original's unwind action 0x633040).
//   EAX = the drawer.
// CDrawThread::Draw (0x0042c710): vtable slot 13, (fullRedraw) ret 4: slot
//   4 (OnStart) first if not initialized; with a drawer: FetchDrawData, then
//   the drawer's frame (0x4b26c0 (data, fullRedraw)) if there is draw data,
//   else DebugLog "DRAW: Kein Daten %i %i" (g_unk7dfd28, g_pathPhase);
//   without one (the debug switch): FetchDrawData, SignalFrameDone
//   (0x42c810), Sleep(60). EAX is not used (CGameDrawThread::Step returns
//   it, CGameThread::Main ignores it); ours: 0x4b26c0's, else 0.
// CDrawThread::FetchDrawData (0x0042c780): inside `try { } catch
//   (Win32::CTimeout* e) { DebugLog "DRAW: Kein Daten %i %i"; delete e
//   (slot 0 with 1, if not null); }`: waits on +0x60 (slot 0 (App::WaitTime
//   (3), 1)), then swaps its draw data with the shared slot
//   (InterlockedExchange(+0x58, +0x5c) into +0x5c). EAX: the exchange's;
//   after a timeout the continuation address 0x42c7cf.
//
// Known difference: CreateDrawer's unwind runs as a __finally (during the
// unwinding, as the original's).

#include "game/graphics/draw_thread_layout.h"
#include "game/graphics/draw_data_slot.h"
#include "msvc6/leftover_register.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "system/threads.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

namespace s3re::game {
void __fastcall DirectX_CGameDrawThread_OnExit(framework::CGameDrawThread* self, void* edx);  // framework/directx_draw_thread.cpp
// Types of the declarations below.
struct DrawDataView;
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall App_WaitTime(std::uint32_t kind);  // framework/wait_times.cpp
void* __fastcall CDrawer_Construct(CDrawer* self, void*, void* thread, const s3re::game::framework::CDirectDraw* directDraw, std::uint32_t lobby);  // graphics/drawer_lifetime.cpp
void __fastcall DrawData_Destroy(DrawDataView* self, void*);  // framework/console_thread_members.cpp
std::uint32_t __fastcall CDrawer_DrawFrame(CDrawer* self, void*, DrawDataView* data, std::uint32_t fullRedraw);  // graphics/frame_drawer.cpp

namespace {

constexpr std::uintptr_t kGameDrawThreadOnExit = 0x005b6670;     // DirectX::CGameDrawThread::OnExit
constexpr std::uintptr_t kDrawDataDestroy = 0x00405a50;          // the draw data's destructor (thiscall, ret)
constexpr std::uintptr_t kDrawerConstruct = 0x0042c820;          // CDrawer::CDrawer(thread, arg, lobby) ret 0Ch
constexpr std::uintptr_t kDrawFrame = 0x004b26c0;                // CDrawer: draws a frame (data, fullRedraw) ret 8
constexpr std::uintptr_t kFetchDrawData = 0x0042c780;
constexpr std::uintptr_t kSignalFrameDone = 0x0042c810;
constexpr std::uintptr_t kWaitTime = 0x0040d0e0;                 // App::WaitTime (fastcall, ECX = kind)

constexpr std::uint32_t kDrawerSize = sizeof(CDrawer);  // 0x5f700
constexpr std::uint32_t kDrawDataWaitKind = 3;      // App::WaitTime's kind for the draw data
constexpr std::uint32_t kNoDrawerSleep = 60;        // ms per step without a drawer
constexpr std::uint32_t kFetchContinuation = 0x42c7cf;  // EAX after FetchDrawData's catch
constexpr std::uint32_t kSlotOnStart = 4;

constexpr char kTimeoutName[] = ".PAVCTimeout@Win32@@";

using gfx::CDrawThread;

using MemberFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using WaitFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t timeout, std::uint32_t flag);
CDrawThread* AsThread(gfx::CDrawThread* self) { return self; }

void LogNoDrawData() { GameDebugLog(texts::kDrawNoData, g_unk7dfd28.get(), g_pathPhase.get()); }

int TimeoutFilter(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(record, type_descriptor::kCTimeoutPointer, kTimeoutName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

// 0x42c7a0..0x42c7cc, FetchDrawData's try block: true when it ended normally.
bool FetchGuarded(CDrawThread* thread, framework::CException** caught) {
    S3RE_TRY_CATCH {
        const std::uint32_t timeout = S3RE_CALL(kWaitTime, App_WaitTime)(kDrawDataWaitKind);
        thread->producer->Wait(timeout, 1);
        thread->draw_data = ExchangeDrawData(thread->shared_slot, thread->draw_data);
        return true;
    } S3RE_CATCH(TimeoutFilter(S3RE_THROWN, caught)) {
        return false;
    } S3RE_CATCH_END
}

// 0x42c6e1: the constructor call; the block is freed when it throws.
void* ConstructDrawer(void* block, CDrawThread* thread) {
    // (the original pushes ECX after `mov cl, [esi+0x70]`: its upper bytes
    // are what operator new left in ECX; the constructor reads the byte only)
    const std::uint32_t lobby = thread->lobby;
    bool constructed = false;
    void* drawer = nullptr;
    S3RE_TRY {
        drawer = static_cast<CDrawer*>(block)->Construct(
            thread, thread->drawer_arg,
            static_cast<std::uint32_t>(lobby));
        constructed = true;
    } S3RE_FINALLY {
        if (!constructed) {
            msvc6::GameOperatorDelete(block);
        }
    } S3RE_END;
    return drawer;
}

}  // namespace

s3re::game::gfx::CDrawThread* __fastcall CDrawThread_Construct(s3re::game::gfx::CDrawThread* self, void* edx);
std::uint32_t __fastcall CDrawThread_Setup(gfx::CDrawThread* self, void* edx, void* slot, s3re::game::framework::CEvent* producer, s3re::game::framework::CEvent* frameDone,
                                           s3re::game::framework::CDirectDraw* drawerArg, std::uint32_t noDrawer,
                                           std::uint32_t startWParam, std::uint32_t lobby);
void __fastcall CDrawThread_OnExit(gfx::CDrawThread* self, void* edx);
framework::CGameDrawer* __fastcall CDrawThread_CreateDrawer(gfx::CDrawThread* self, void* edx);
std::uint32_t __fastcall CDrawThread_Draw(gfx::CDrawThread* self, void* edx, std::uint32_t fullRedraw);
void __fastcall CDrawThread_FetchDrawData(gfx::CDrawThread* self, void* edx);

using ConstructFn = decltype(&CDrawThread_Construct);
using SetupFn = decltype(&CDrawThread_Setup);
using ThreadFn = decltype(&CDrawThread_OnExit);
using DrawFn = decltype(&CDrawThread_Draw);

S3RE_HOOK(0x0042c2d0, CDrawThread_Construct, decltype(&CDrawThread_Construct), Original_CDrawThread_Construct, CDrawThread_Construct);
S3RE_HOOK(0x0042c350, CDrawThread_Setup, decltype(&CDrawThread_Setup), Original_CDrawThread_Setup, CDrawThread_Setup);
S3RE_HOOK(0x0042c670, CDrawThread_OnExit, decltype(&CDrawThread_OnExit), Original_CDrawThread_OnExit, CDrawThread_OnExit);
S3RE_HOOK(0x0042c6a0, CDrawThread_CreateDrawer, decltype(&CDrawThread_CreateDrawer), Original_CDrawThread_CreateDrawer,
          CDrawThread_CreateDrawer);
S3RE_HOOK(0x0042c710, CDrawThread_Draw, DrawFn, Original_CDrawThread_Draw, CDrawThread_Draw);
S3RE_HOOK(0x0042c780, CDrawThread_FetchDrawData,decltype(&CDrawThread_FetchDrawData), Original_CDrawThread_FetchDrawData,
          CDrawThread_FetchDrawData);

// Purpose: constructor of the in-game draw thread.
s3re::game::gfx::CDrawThread* __fastcall CDrawThread_Construct(s3re::game::gfx::CDrawThread* self, void* /*edx*/) {
    return ::new (self) CDrawThread;
}

gfx::CDrawThread::CDrawThread()
    : drawer_arg(nullptr),
      shared_slot(nullptr),
      draw_data(nullptr),
      producer(nullptr),
      frame_done(nullptr),
      no_drawer(0),
      initialized(0),
      lobby(0) {
    framework::CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCDrawThread);
    S3RE_ORIGINAL_VTABLE(handlePart, kCDrawThread_sub4);
    wait_inactive = 1;
}

// Purpose: hands the draw thread the objects it shares with the logic
// thread (the draw-data slot and the two events) and its options.
std::uint32_t __fastcall CDrawThread_Setup(gfx::CDrawThread* self, void* /*edx*/, void* slot, s3re::game::framework::CEvent* producer, s3re::game::framework::CEvent* frameDone,
                                           s3re::game::framework::CDirectDraw* drawerArg, std::uint32_t noDrawer,
                                           std::uint32_t startWParam, std::uint32_t lobby) {
    self->shared_slot = static_cast<DrawDataView**>(slot);
    self->producer = producer;
    self->frame_done = frameDone;
    self->drawer_arg = drawerArg;
    self->no_drawer = static_cast<std::uint8_t>(noDrawer);
    self->start_wparam = startWParam;
    self->lobby = static_cast<std::uint8_t>(lobby);
    return msvc6::ByteOverLeftover(frameDone, self->lobby);
}

// Purpose: the draw thread's shutdown: frees its draw data, then the
// framework part's shutdown (the drawer).
void __fastcall CDrawThread_OnExit(gfx::CDrawThread* self, void* /*edx*/) {
    self->CDrawThread::OnExit();
}

void gfx::CDrawThread::OnExit() {
    DrawDataView* const data = draw_data;
    if (data != nullptr) {
        S3RE_CALL(kDrawDataDestroy, DrawData_Destroy)(data, nullptr);
        msvc6::GameOperatorDelete(data);
    }
    draw_data = nullptr;
    S3RE_CALL(0x005b6670, DirectX_CGameDrawThread_OnExit)(this, nullptr);
}

// Purpose: creates the thread's drawer (the in-game CDrawer).
framework::CGameDrawer* __fastcall CDrawThread_CreateDrawer(gfx::CDrawThread* self, void* /*edx*/) {
    return self->CDrawThread::CreateDrawer();
}

framework::CGameDrawer* gfx::CDrawThread::CreateDrawer() {
    void* const block = msvc6::GameOperatorNew(kDrawerSize);
    if (block == nullptr) {
        drawer = nullptr;
        return nullptr;
    }
    drawer = static_cast<framework::CGameDrawer*>(ConstructDrawer(block, this));
    return drawer;
}

// Purpose: one frame of the draw thread: takes the newest draw data and
// draws it (or, without a drawer, only takes it).
std::uint32_t __fastcall CDrawThread_Draw(gfx::CDrawThread* self, void* /*edx*/, std::uint32_t fullRedraw) {
    return self->CDrawThread::Draw(fullRedraw);
}

std::uint32_t gfx::CDrawThread::Draw(std::uint32_t fullRedraw) {
    if (initialized == 0) {
        OnStart();
    }
    if (no_drawer != 0) {
        FetchDrawData();
        SignalFrameDone();
        PauseThread(kNoDrawerSleep);
        return 0;
    }
    FetchDrawData();
    if (draw_data != nullptr) {
        return static_cast<CDrawer *>(drawer)
            ->DrawFrame(draw_data, fullRedraw);
    }
    LogNoDrawData();
    return 0;
}

// Purpose: waits (with a timeout) for the logic thread's next draw data
// and takes it, leaving the old one in the shared slot for refilling.
void __fastcall CDrawThread_FetchDrawData(gfx::CDrawThread* self, void* /*edx*/) {
    framework::CException* caught = nullptr;
    if (FetchGuarded(self, &caught)) {
        return;
    }
    LogNoDrawData();
    if (caught != nullptr) {
        msvc6::DeleteCaughtException(caught);
    }
}

}  // namespace s3re::game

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
#include "msvc6/leftover_register.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "game/framework/thread_test_parts.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_class.h"

#include <windows.h>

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

int TimeoutFilter(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(record, type_descriptor::kCTimeoutPointer, kTimeoutName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// 0x42c7a0..0x42c7cc, FetchDrawData's try block: true when it ended normally.
bool FetchGuarded(CDrawThread* thread, std::uint32_t* result, void** caught) {
    __try {
        const std::uint32_t timeout = S3RE_CALL(kWaitTime, App_WaitTime)(kDrawDataWaitKind);
        thread->producer->Wait(timeout, 1);
        const std::int32_t previous = g_importInterlockedExchange.get()(
            thread->shared_slot, static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(thread->draw_data)));
        thread->draw_data = reinterpret_cast<void*>(static_cast<std::uintptr_t>(previous));
        *result = static_cast<std::uint32_t>(previous);
        return true;
    } __except (TimeoutFilter(GetExceptionInformation()->ExceptionRecord, caught)) {
        return false;
    }
}

// 0x42c6e1: the constructor call; the block is freed when it throws.
void* ConstructDrawer(void* block, CDrawThread* thread) {
    // (the original pushes ECX after `mov cl, [esi+0x70]`: its upper bytes
    // are what operator new left in ECX; the constructor reads the byte only)
    const std::uint32_t lobby = thread->lobby;
    bool constructed = false;
    void* drawer = nullptr;
    __try {
        drawer = static_cast<CDrawer*>(block)->Construct(
            thread, thread->drawer_arg,
            static_cast<std::uint32_t>(lobby));
        constructed = true;
    } __finally {
        if (!constructed) {
            msvc6::GameOperatorDelete(block);
        }
    }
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
    self->shared_slot = static_cast<volatile std::int32_t*>(slot);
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
    void* const data = draw_data;
    if (data != nullptr) {
        S3RE_CALL(kDrawDataDestroy, DrawData_Destroy)(static_cast<DrawDataView*>(data), nullptr);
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
        g_importSleep.get()(kNoDrawerSleep);
        return 0;
    }
    FetchDrawData();
    if (draw_data != nullptr) {
        return static_cast<CDrawer *>(drawer)
            ->DrawFrame(static_cast<DrawDataView*>(draw_data), fullRedraw);
    }
    LogNoDrawData();
    return 0;
}

// Purpose: waits (with a timeout) for the logic thread's next draw data
// and takes it, leaving the old one in the shared slot for refilling.
void __fastcall CDrawThread_FetchDrawData(gfx::CDrawThread* self, void* /*edx*/) {
    std::uint32_t result = 0;
    void* caught = nullptr;
    if (FetchGuarded(self, &result, &caught)) {
        return;
    }
    LogNoDrawData();
    if (caught != nullptr) {
        msvc6::DeleteCaughtException(caught);
    }
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a thread image (random bytes; vtable slot 4 a recording fake), the
// callees as recording stubs (the drawer's constructor may throw, the
// producer's Wait (a fake object) may throw a CTimeout or another game
// exception), Sleep's and InterlockedExchange's imports recording fakes,
// DebugLog captured. Draw data and drawer blocks are real game-heap
// blocks (freed by the code under test or afterwards); their addresses
// are recorded as "the block".
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kBlockTag = 0xb10c0000u;

struct Script {
    test::Rng rng{0};
    std::vector<std::uint32_t> log;
    std::uint32_t base = 0;
    std::uint32_t block = 0;  // the heap block of this run
    std::uintptr_t throwInfo = 0;  // thrown by the producer's Wait / the drawer's constructor
    void* thrownObject = nullptr;
};
Script* g_script = nullptr;

std::uint32_t Rel(std::uint32_t address) {
    if (address == g_script->block && address != 0) {
        return kBlockTag;
    }
    return address - g_script->base;
}

void MaybeThrow() {
    if (g_script->throwInfo == 0) {
        return;
    }
    void* object = g_script->thrownObject;
    msvc6::ThrowObject(&object, g_script->throwInfo);
}

std::uint32_t __fastcall FakeOnStart(void* self, void*) {
    g_script->log.insert(g_script->log.end(), {0x0545u, Rel(reinterpret_cast<std::uint32_t>(self))});
    return g_script->rng.Next32();
}
std::uint32_t __fastcall FakeWait(void* self, void*, std::uint32_t timeout, std::uint32_t flag) {
    g_script->log.insert(g_script->log.end(), {0xa17u, Rel(reinterpret_cast<std::uint32_t>(self)), timeout, flag});
    MaybeThrow();
    return g_script->rng.Next32();
}
std::uint32_t __fastcall FakeExceptionDelete(void* self, void*, std::uint32_t flags) {
    g_script->log.insert(g_script->log.end(), {0xe0de1u, Rel(reinterpret_cast<std::uint32_t>(self)), flags});
    return 0;
}
void __stdcall FakeSleep(std::uint32_t milliseconds) {
    g_script->log.insert(g_script->log.end(), {0x51ee9u, milliseconds});
}
std::int32_t __stdcall FakeExchange(volatile std::int32_t* target, std::int32_t value) {
    // (the value is the fixture's random draw-data pointer: recorded as it is)
    g_script->log.insert(g_script->log.end(), {0xec5u, Rel(reinterpret_cast<std::uint32_t>(target)),
                                               static_cast<std::uint32_t>(value)});
    return static_cast<std::int32_t>(g_script->rng.Next32());
}

struct Fixture {
    msvc6::ObjectBytes<CDrawThread> thread;
    std::uint8_t threadRest[0x20];
    const void* producerVtable;
    const void* exceptionVtable;
    std::uint8_t exceptionRest[0x1c];  // (CatchGameException reads a CHResult's code at +0x18)
    std::int32_t slot;
};

enum class Target { Construct, Setup, OnExit, CreateDrawer, Draw, FetchDrawData };

struct Functions {
    ConstructFn construct;
    SetupFn setup;
    ThreadFn onExit;
    decltype(&CDrawThread_CreateDrawer) createDrawer;
    DrawFn draw;
    decltype(&CDrawThread_FetchDrawData) fetchDrawData;
};

struct Case {
    Fixture fixture;
    std::uint64_t seed;
    std::uint32_t args[7];
    bool hasData;
    std::uintptr_t throwInfo;
};

struct Outcome {
    std::uint32_t eax = 0;
    Fixture fixture;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    std::vector<DebugLogCall> logs;
    test::CaughtException caught;
};

struct Guarded {
    const Functions* f;
    Target target;
    CDrawThread* thread;
    const std::uint32_t* args;
};

std::uint32_t CallTarget(const Guarded* g) {
    const std::uint32_t* a = g->args;
    switch (g->target) {
        case Target::Construct: return Rel(reinterpret_cast<std::uint32_t>(g->f->construct(g->thread, nullptr)));
        case Target::Setup:
            return g->f->setup(g->thread, nullptr, reinterpret_cast<void*>(a[0]), test::AnyPointer(a[1]),
                               test::AnyPointer(a[2]), test::AnyPointer(a[3]), a[4], a[5], a[6]);
        case Target::OnExit: return (g->f->onExit(g->thread, nullptr), 0u);
        case Target::CreateDrawer: return Rel(reinterpret_cast<std::uint32_t>(g->f->createDrawer(g->thread, nullptr)));
        case Target::Draw: g->f->draw(g->thread, nullptr, a[0]); return 0;  // (EAX not used, see above)
        case Target::FetchDrawData: return (g->f->fetchDrawData(g->thread, nullptr), 0u);
    }
    return 0;
}

void GuardedCall(const Guarded* g, std::uint32_t* eax, test::CaughtException* caught) {
    __try {
        *eax = CallTarget(g);
    } __except (test::CatchGameException(GetExceptionInformation(), caught)) {
    }
}

Outcome Run(const Case& c, Target target, const Functions& f) {
    Outcome out;
    Script script;
    script.rng = test::Rng(c.seed);
    script.throwInfo = c.throwInfo;
    g_script = &script;
    out.fixture = c.fixture;
    Fixture& fx = out.fixture;
    script.base = reinterpret_cast<std::uint32_t>(&fx);
    script.thrownObject = &fx.exceptionVtable;

    static void* threadVtable[16] = {};
    threadVtable[kSlotOnStart] = reinterpret_cast<void*>(&FakeOnStart);
    static void* producerVtable[1] = {reinterpret_cast<void*>(&FakeWait)};
    static void* exceptionVtable[1] = {reinterpret_cast<void*>(&FakeExceptionDelete)};
    msvc6::StoreVtableWord(fx.thread.get(), static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(threadVtable)));
    fx.producerVtable = producerVtable;
    fx.exceptionVtable = exceptionVtable;
    fx.thread->producer = reinterpret_cast<framework::CEvent*>(&fx.producerVtable);
    fx.thread->shared_slot = &fx.slot;
    if (target == Target::OnExit) {
        fx.thread->draw_data = c.hasData ? msvc6::GameOperatorNew(16) : nullptr;
        script.block = reinterpret_cast<std::uint32_t>(fx.thread->draw_data);
    }

    const void* sleep = reinterpret_cast<const void*>(&FakeSleep);
    const void* exchange = reinterpret_cast<const void*>(&FakeExchange);
    test::PatchBytes(g_importSleep.address(), &sleep, sizeof(sleep));
    test::PatchBytes(g_importInterlockedExchange.address(), &exchange, sizeof(exchange));
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(&fx));
        auto value = [&](CGameData*, std::uint32_t, const std::uint32_t*) { return script.rng.Next32(); };
        auto self = [&](CGameData*, std::uint32_t object, const std::uint32_t*) { return object + script.base; };
        stubs.Install<0, framework::thread_parts::kEventConstruct>(self);
        stubs.Install<4, framework::thread_parts::kEventCreate>(value);
        stubs.Install<0, framework::thread_parts::kSectionConstruct>(self);
        stubs.Install<0, kGameDrawThreadOnExit>(value);
        stubs.Install<0, kDrawDataDestroy>(value);
        stubs.Install<3, kDrawerConstruct>([&](CGameData*, std::uint32_t self, const std::uint32_t*) {
            script.block = self + script.base;
            MaybeThrow();
            return self + script.base;
        });
        stubs.Install<2, kDrawFrame>(value);
        stubs.Install<0, kSignalFrameDone>(value);
        stubs.Install<0, kWaitTime>([&](CGameData*, std::uint32_t, const std::uint32_t*) {
            return script.rng.Below(5000);
        });
        if (target == Target::Draw) {
            stubs.Install<0, kFetchDrawData>([&](CGameData*, std::uint32_t, const std::uint32_t*) {
                // (FetchDrawData's effect: sometimes no draw data)
                fx.thread->draw_data = script.rng.Chance(1, 4) ? nullptr : reinterpret_cast<void*>(0xda7a);
                return script.rng.Next32();
            });
        }
        DebugLogRecorder logs;
        const Guarded g{&f, target, fx.thread.get(), c.args};
        GuardedCall(&g, &out.eax, &out.caught);
        out.logs = logs.Take();
        out.calls = stubs.Take();
    }
    test::UnpatchBytes(g_importInterlockedExchange.address());
    test::UnpatchBytes(g_importSleep.address());
    if (target == Target::Construct) {  // CGameThread's event and section: heap blocks, other ones each run
        for (test::StubCall& call : out.calls) {
            const std::uint32_t object = call.self + script.base;
            call.self = object == reinterpret_cast<std::uint32_t>(fx.thread->event)     ? 0xe0e0
                        : object == reinterpret_cast<std::uint32_t>(fx.thread->section) ? 0xc5c5
                                                                                        : call.self;
        }
        msvc6::GameOperatorDelete(fx.thread->event);
        msvc6::GameOperatorDelete(fx.thread->section);
        fx.thread->event = nullptr;
        fx.thread->section = nullptr;
    }
    for (test::StubCall& call : out.calls) {
        if (call.callee == kDrawerConstruct) {
            call.self = kBlockTag;
            call.args[0] -= script.base;                  // the thread
            call.args[2] &= 0xff;  // the lobby byte (the upper bytes: ECX as operator new left it)
        } else if (call.self + script.base == script.block && script.block != 0) {
            call.self = kBlockTag;
        } else if (call.callee == kWaitTime || call.callee == kDrawFrame) {
            call.self += script.base;  // (ECX: the wait kind; the drawer pointer, random)
        }
    }
    if (target == Target::CreateDrawer && out.caught.threw == false && script.block != 0) {
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(script.block));  // (the stub constructed nothing)
    }
    auto unpoint = [&](auto& field) {
        const auto value = reinterpret_cast<std::uint32_t>(field);
        if (value != 0 && value == script.block) {
            field = reinterpret_cast<std::remove_reference_t<decltype(field)>>(kBlockTag);
        } else if (value - script.base < sizeof(Fixture)) {
            field = reinterpret_cast<std::remove_reference_t<decltype(field)>>(0xf1000000u + (value - script.base));
        }
    };
    unpoint(fx.thread->drawer);
    unpoint(fx.thread->draw_data);
    unpoint(fx.thread->producer);
    unpoint(fx.thread->shared_slot);
    unpoint(fx.thread->frame_done);
    if (msvc6::VtableWord(fx.thread.get()) == static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(threadVtable))) {
        msvc6::StoreVtableWord(fx.thread.get(), 0);
    }
    fx.producerVtable = nullptr;
    fx.exceptionVtable = nullptr;
    if (out.eax == script.block && out.eax != 0) {
        out.eax = kBlockTag;
    }
    out.log = script.log;
    g_script = nullptr;
    return out;
}

Case MakeCase(test::Rng& rng, Target target) {
    Case c;
    rng.Fill(&c.fixture, sizeof(c.fixture));
    c.seed = rng.Next64();
    for (std::uint32_t& a : c.args) {
        a = rng.Next32();
    }
    c.args[0] = rng.Chance(1, 2) ? rng.Below(2) : c.args[0];
    c.hasData = rng.Chance(2, 3);
    c.fixture.thread->no_drawer = static_cast<std::uint8_t>(rng.Chance(2, 3) ? 0 : rng.Below(256));
    c.fixture.thread->initialized = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 1 : rng.Below(2));
    c.throwInfo = 0;
    if ((target == Target::FetchDrawData || target == Target::CreateDrawer) && rng.Chance(1, 3)) {
        static const std::uintptr_t kInfos[] = {throw_info::kCTimeoutPointer, throw_info::kCTimeoutPointer,
                                                    throw_info::kCHResultPointer, throw_info::kAppNotActiveException};
        c.throwInfo = kInfos[rng.Below(4)];
    }
    return c;
}

const Functions kOurs{CDrawThread_Construct, CDrawThread_Setup, test::AnyFunction(CDrawThread_OnExit),
                          CDrawThread_CreateDrawer, CDrawThread_Draw, test::AnyFunction(CDrawThread_FetchDrawData)};

void Compare(test::Context& ctx, Target target, const Functions& f, int cases) {
    const Functions originals{Original_CDrawThread_Construct, Original_CDrawThread_Setup,
                              test::AnyFunction(Original_CDrawThread_OnExit),    Original_CDrawThread_CreateDrawer,
                              Original_CDrawThread_Draw,      test::AnyFunction(Original_CDrawThread_FetchDrawData)};
    const std::int32_t saved7dfd28 = g_unk7dfd28;
    for (int i = 0; i < cases; ++i) {
        const Case c = MakeCase(ctx.rng(), target);
        g_unk7dfd28 = static_cast<std::int32_t>(ctx.rng().Next32());
        const Outcome expected = Run(c, target, originals);
        const Outcome actual = Run(c, target, f);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same &= S3RE_EXPECT_MEM_EQ(&expected.fixture, &actual.fixture, sizeof(Fixture));
        same &= S3RE_EXPECT(expected.log == actual.log);
        same &= S3RE_EXPECT(expected.calls == actual.calls);
        same &= S3RE_EXPECT(expected.logs == actual.logs);
        same &= S3RE_EXPECT(expected.caught == actual.caught);
        if (!same) {
            for (const Outcome* o : {&expected, &actual}) {
                for (const test::StubCall& call : o->calls) {
                    ctx.Fail(__FILE__, __LINE__, "  call %x self %x args %x %x %x", call.callee, call.self,
                             call.args[0], call.args[1], call.args[2]);
                }
                for (std::uint32_t v : o->log) {
                    ctx.Fail(__FILE__, __LINE__, "  log %x", v);
                }
            }
            ctx.Fail(__FILE__, __LINE__, "  case %d (target %d)", i, static_cast<int>(target));
            break;
        }
    }
    g_unk7dfd28 = saved7dfd28;
}

// Wrong: the timeout's DebugLog is skipped.
std::uint32_t __fastcall WrongFetchDrawData(void* self, void* /*edx*/) {
    std::uint32_t result = 0;
    void* caught = nullptr;
    if (FetchGuarded(AsThread(reinterpret_cast<gfx::CDrawThread*>(self)), &result, &caught)) {
        return result;
    }
    if (caught != nullptr) {
        msvc6::DeleteCaughtException(caught);
    }
    return kFetchContinuation;
}

// Wrong: OnStart is called even when the thread is initialized.
std::uint32_t __fastcall WrongDraw(gfx::CDrawThread* self, void* edx, std::uint32_t fullRedraw) {
    CDrawThread* const thread = AsThread(self);
    if (thread->initialized != 0) {
        thread->OnStart();
    }
    return CDrawThread_Draw(self, edx, fullRedraw);
}

}  // namespace

S3RE_TEST(CDrawThread_Construct_MatchesOriginal) { Compare(ctx, Target::Construct, kOurs, 200); }
S3RE_TEST(CDrawThread_Setup_MatchesOriginal) { Compare(ctx, Target::Setup, kOurs, 300); }
S3RE_TEST(CDrawThread_OnExit_MatchesOriginal) { Compare(ctx, Target::OnExit, kOurs, 300); }
S3RE_TEST(CDrawThread_CreateDrawer_MatchesOriginal) { Compare(ctx, Target::CreateDrawer, kOurs, 300); }
S3RE_TEST(CDrawThread_Draw_MatchesOriginal) { Compare(ctx, Target::Draw, kOurs, 1000); }
S3RE_TEST(CDrawThread_Draw_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Functions wrong = kOurs;
    wrong.draw = static_cast<DrawFn>(test::AnyFunction(&WrongDraw));
    Compare(probe, Target::Draw, wrong, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
S3RE_TEST(CDrawThread_FetchDrawData_MatchesOriginal) { Compare(ctx, Target::FetchDrawData, kOurs, 1000); }
S3RE_TEST(CDrawThread_FetchDrawData_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Functions wrong = kOurs;
    wrong.fetchDrawData = test::AnyFunction(&WrongFetchDrawData);
    Compare(probe, Target::FetchDrawData, wrong, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

// DirectX::CGameThread / CGameDrawThread members (DirectX\Gamebase.cpp;
// re/ui_classes.md, "CDrawThread"): the draw thread's start, its per-step
// frame and the drawer it owns.
//
// Layout (the full object; CWin32Handle, the virtual base, at +4):
// CGameThread +0x28 active (byte); CGameDrawThread +0x44 the drawer (a
// DirectX::CGameDrawer), +0x48 the game window, +0x4c frames drawn, +0x50
// full redraw flag. g_drawThread (0x7e8bec) is the draw thread.
//
// CGameThread::Start (0x005b6130): thiscall (): Win32::CThread::Start
//   (0x60e060) with the application's CWin32Handle part as the parameter
//   (g_app + 4 + the offset in its vbtable's second entry; 0 without an
//   application). EAX = Start's.
// CGameThread::OnActivate (0x005b6520): vtable slot 10, (active) ret 4:
//   +0x28 = active's low byte. EAX: AL = that byte (the upper bytes are the
//   caller's in the original; nobody reads them).
// CGameDrawThread::CGameDrawThread (0x005b6530): CGameThread's constructor
//   (0x5b5f60), +0x50 = 1, +0x44 / +0x48 / +0x4c = 0, vtables 0x65ca40 /
//   0x65ca34, g_drawThread = this. EAX = this.
// CGameDrawThread::~CGameDrawThread (0x005b65a0): ECX = the CWin32Handle
//   part (this + 4): vtables back to 0x65ca40 / 0x65ca34, g_drawThread = 0,
//   then (a tail jump) ~CGameThread (0x5b60a0). EAX = ~CGameThread's.
// CGameDrawThread::StartWithWindow (0x005b65c0): vtable slot 11, (window)
//   ret 4: +0x48 = window, then CGameThread::Start. EAX = Start's.
// CGameDrawThread::OnStart (0x005b65d0): vtable slot 4: CGameThread::OnStart
//   (0x5b6160); then, inside `try { } catch (...) { if (drawer) delete
//   drawer (slot 0 with 1, +0x44 not cleared); CGameThread::OnExit
//   (0x5b6470); throw; }`: slot 12 (CreateDrawer), Win32::ThrowOutOfMemory
//   ("lpDrawer", Gamebase.cpp line 506) when +0x44 is still null, and the
//   drawer's slot 7 (Initialize) with the window. EAX = slot 7's.
// CGameDrawThread::OnExit (0x005b6670): vtable slot 6: with a drawer, its
//   slot 8 (Shutdown), its deleting destructor (slot 0 with 1, if +0x44 is
//   still set), +0x44 = 0, CGameThread::OnExit. EAX: OnExit's; without a
//   drawer the caller's (ours: 0; CThread::Execute 0x60e2d0 ignores slot
//   6's EAX).
// CGameDrawThread::Step (0x005b66a0): vtable slot 9: +0x4c += 1; inside
//   `try { } catch (DirectX::CAppNotActiveException* e) { delete e (slot 0
//   with 1, if not null); }`: slot 13 (Draw) with the full redraw flag,
//   then the flag = 0 (skipped when the exception came). EAX: slot 13's;
//   after a caught exception the continuation address 0x5b66dd (MSVC's
//   catch returns it in EAX; nobody reads it, CGameThread::Main ignores
//   Step's EAX).
// CGameDrawThread::OnActivate (0x005b6710): vtable slot 10, (active) ret 4:
//   +0x50 = 1 (redraw completely), then CGameThread::OnActivate. EAX: its.
//
// OnStart's catch (...) goes through msvc6::CatchAllCleanUpRethrow: the
// inner frames unwind first (CDrawThread::CreateDrawer's unwind frees a
// drawer whose constructor threw; ThrowOutOfMemory's frees its message),
// then the cleanup, then the same exception goes on, as in the original
// (b2-part4; was an SEH filter). Step's typed catch is a filter that
// matches like MSVC's handler (msvc6/catch_match.h) and an __except block.

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"
#include "test/unwind_marker.h"
#include "game/call.h"
#include "game/framework/thread_layout.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_class.h"

#include <windows.h>

#include <cstddef>
#include <type_traits>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);  // framework/win32_errors.cpp
void __fastcall DirectX_CGameThread_OnStart(framework::CGameThread* self, void* edx);  // framework/directx_com_start.cpp
void __fastcall DirectX_CGameThread_OnExit(framework::CGameThread* self, void* edx);  // framework/win32_synchronize.cpp
std::uint32_t __fastcall DirectX_CGameThread_OnActivate(framework::CGameThread* self, void* edx, std::uint32_t active);

namespace {

constexpr std::uintptr_t kThreadStart = 0x0060e060;          // Win32::CThread::Start(parameter) ret 4
constexpr std::uintptr_t kEventConstruct = 0x0060c510;       // Win32::CEvent::CEvent (called by CGameThread's constructor)
constexpr std::uintptr_t kEventCreate = 0x0060c530;          // Win32::CEvent::Create (the same)
constexpr std::uintptr_t kSectionConstruct = 0x0060d650;     // Win32::CCriticalSection::CCriticalSection (the same)
constexpr std::uintptr_t kHandleClose = 0x0060bf20;          // Win32::CWin32Handle::Close (called by ~CWin32Handle)
constexpr std::uintptr_t kGameThreadOnStart = 0x005b6160;    // DirectX::CGameThread::OnStart() ret
constexpr std::uintptr_t kGameThreadOnExit = 0x005b6470;     // DirectX::CGameThread::OnExit() ret
constexpr std::uintptr_t kGameThreadStart = 0x005b6130;
constexpr std::uintptr_t kGameThreadOnActivate = 0x005b6520;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;     // Win32::ThrowOutOfMemory(name, file; line)

constexpr std::uint32_t kStepContinuation = 0x5b66dd;            // EAX after Step's catch
constexpr std::uint32_t kDrawerCheckLine = 506;                  // Gamebase.cpp, the lpDrawer check

// Virtual slots (indexes).
constexpr std::uint32_t kSlotDelete = 0;          // scalar deleting destructor (1)
constexpr std::uint32_t kSlotCreateDrawer = 12;   // CGameDrawThread
constexpr std::uint32_t kSlotDraw = 13;           // CGameDrawThread (full redraw)
constexpr std::uint32_t kDrawerSlotInitialize = 7;   // CGameDrawer (window)
constexpr std::uint32_t kDrawerSlotShutdown = 8;     // CGameDrawer

constexpr char kAppNotActiveName[] = ".PAVCAppNotActiveException@DirectX@@";
const std::uintptr_t kAppNotActiveDescriptor = type_descriptor::kCAppNotActiveExceptionPointer;

using framework::CGameDrawThread;

using MemberFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Member1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t argument);

CGameDrawThread* AsThread(framework::CGameDrawThread* self) { return self; }

// CGameDrawThread as its hooked constructor builds it: with the class's own
// vtable (CreateDrawer and Draw are pure), so this class's isn't stored.
struct __declspec(novtable) GameDrawThreadPart : CGameDrawThread {
    framework::CGameDrawer* CreateDrawer() override { return nullptr; }
    std::uint32_t Draw(std::uint32_t) override { return 0; }
};

// 0x5b6641: catch (...) { delete drawer; CGameThread::OnExit; throw; }.
void CleanUpFailedStart(CGameDrawThread* thread) {
    if (thread->drawer != nullptr) {
        thread->drawer->Virtual().DeletingDestructor(1);
    }
    S3RE_CALL(kGameThreadOnExit, DirectX_CGameThread_OnExit)(thread, nullptr);
}

// 0x5b6606..0x5b662d, OnStart's try block.
std::uint32_t CreateAndInitializeDrawer(CGameDrawThread* thread) {
    std::uint32_t result = 0;
    msvc6::CatchAllCleanUpRethrow(
        [&] {
            thread->CreateDrawer();
            if (thread->drawer == nullptr) {
                S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
                    texts::kDrawerNotNull, texts::kGamebaseFile, kDrawerCheckLine);
            }
            result = thread->drawer->Virtual().Initialize(thread->window);
        },
        [&] { CleanUpFailedStart(thread); });
    return result;
}

int AppNotActiveFilter(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(record, kAppNotActiveDescriptor, kAppNotActiveName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// 0x5b66d7..0x5b66da, Step's try block: true when it ended normally.
bool DrawFrameGuarded(CGameDrawThread* thread, std::uint32_t* result, void** caught) {
    __try {
        *result = thread->Draw(thread->full_redraw);
        thread->full_redraw = 0;
        return true;
    } __except (AppNotActiveFilter(GetExceptionInformation()->ExceptionRecord, caught)) {
        return false;
    }
}

}  // namespace

std::uint32_t __fastcall DirectX_CGameThread_Start(framework::CGameThread* self, void* edx);
std::uint32_t __fastcall DirectX_CGameThread_OnActivate(framework::CGameThread* self, void* edx, std::uint32_t active);
s3re::game::framework::CGameDrawThread* __fastcall DirectX_CGameDrawThread_Construct(s3re::game::framework::CGameDrawThread* self, void* edx);
void __fastcall DirectX_CGameDrawThread_Destroy(s3re::game::framework::CWin32Handle* handle, void* edx);
std::uint32_t __fastcall DirectX_CGameDrawThread_StartWithWindow(framework::CGameDrawThread* self, void* edx, void* window);
void __fastcall DirectX_CGameDrawThread_OnStart(framework::CGameDrawThread* self, void* edx);
void __fastcall DirectX_CGameDrawThread_OnExit(framework::CGameDrawThread* self, void* edx);
std::uint32_t __fastcall DirectX_CGameDrawThread_Step(framework::CGameDrawThread* self, void* edx);
std::uint32_t __fastcall DirectX_CGameDrawThread_OnActivate(framework::CGameDrawThread* self, void* edx, std::uint32_t active);

using ThreadFn = decltype(&DirectX_CGameThread_Start);
using ThreadArgFn = decltype(&DirectX_CGameThread_OnActivate);
using ConstructFn = decltype(&DirectX_CGameDrawThread_Construct);
using StartWithWindowFn = decltype(&DirectX_CGameDrawThread_StartWithWindow);

S3RE_HOOK(0x005b6130, DirectX_CGameThread_Start, ThreadFn, Original_DirectX_CGameThread_Start,
          DirectX_CGameThread_Start);
S3RE_HOOK(0x005b6520, DirectX_CGameThread_OnActivate, ThreadArgFn, Original_DirectX_CGameThread_OnActivate,
          DirectX_CGameThread_OnActivate);
S3RE_HOOK(0x005b6530, DirectX_CGameDrawThread_Construct, decltype(&DirectX_CGameDrawThread_Construct), Original_DirectX_CGameDrawThread_Construct,
          DirectX_CGameDrawThread_Construct);
S3RE_HOOK(0x005b65a0, DirectX_CGameDrawThread_Destroy,decltype(&DirectX_CGameDrawThread_Destroy), Original_DirectX_CGameDrawThread_Destroy,
          DirectX_CGameDrawThread_Destroy);
S3RE_HOOK(0x005b65c0, DirectX_CGameDrawThread_StartWithWindow, StartWithWindowFn,
          Original_DirectX_CGameDrawThread_StartWithWindow, DirectX_CGameDrawThread_StartWithWindow);
S3RE_HOOK(0x005b65d0, DirectX_CGameDrawThread_OnStart,decltype(&DirectX_CGameDrawThread_OnStart), Original_DirectX_CGameDrawThread_OnStart,
          DirectX_CGameDrawThread_OnStart);
S3RE_HOOK(0x005b6670, DirectX_CGameDrawThread_OnExit,decltype(&DirectX_CGameDrawThread_OnExit), Original_DirectX_CGameDrawThread_OnExit,
          DirectX_CGameDrawThread_OnExit);
S3RE_HOOK(0x005b66a0, DirectX_CGameDrawThread_Step, decltype(&DirectX_CGameDrawThread_Step), Original_DirectX_CGameDrawThread_Step,
          DirectX_CGameDrawThread_Step);
S3RE_HOOK(0x005b6710, DirectX_CGameDrawThread_OnActivate, decltype(&DirectX_CGameDrawThread_OnActivate), Original_DirectX_CGameDrawThread_OnActivate,
          DirectX_CGameDrawThread_OnActivate);

// Purpose: starts a game thread, with the application as its parent.
std::uint32_t __fastcall DirectX_CGameThread_Start(framework::CGameThread* self, void* /*edx*/) {
    framework::CApplication* const app = g_app;
    framework::CThread* parent = 0;
    if (app != nullptr) {
        // The application's virtual base: its vbtable (at +4) holds the offset.
        parent = framework::VirtualBase<framework::CThread>(&app->vbtable, 1);
    }

    return self->CThread::Start(parent);
}

// Purpose: records whether the application is active (the game threads
// pause while it is not).
std::uint32_t __fastcall DirectX_CGameThread_OnActivate(framework::CGameThread* self, void* /*edx*/, std::uint32_t active) {
    return self->CGameThread::OnActivate(active);
}

std::uint32_t framework::CGameThread::OnActivate(std::uint32_t active_) {
    const auto value = static_cast<std::uint8_t>(active_);
    active = value;
    return value;
}

// Purpose: constructor of the draw thread's framework part; registers it
// as the game's draw thread.
s3re::game::framework::CGameDrawThread* __fastcall DirectX_CGameDrawThread_Construct(s3re::game::framework::CGameDrawThread* self, void* /*edx*/) {
    return ::new (self) GameDrawThreadPart;
}

framework::CGameDrawThread::CGameDrawThread() : drawer(nullptr), window(nullptr), frames(0), full_redraw(1) {
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCGameDrawThread);
    S3RE_ORIGINAL_VTABLE(handlePart, kCGameDrawThread_sub4);
    g_drawThread = this;
}

// Purpose: destructor of the draw thread's framework part (ECX is its
// CWin32Handle part, 4 bytes in).
void __fastcall DirectX_CGameDrawThread_Destroy(s3re::game::framework::CWin32Handle* handle, void* /*edx*/) {
    framework::ObjectOfHandle<CGameDrawThread>(handle)->CGameDrawThread::~CGameDrawThread();
}

framework::CGameDrawThread::~CGameDrawThread() noexcept(false) {
    CWin32Handle* const handlePart = this;
    S3RE_ORIGINAL_VTABLE(this, kCGameDrawThread);
    S3RE_ORIGINAL_VTABLE(handlePart, kCGameDrawThread_sub4);
    g_drawThread = nullptr;
}

// Purpose: starts the draw thread for the game window.
std::uint32_t __fastcall DirectX_CGameDrawThread_StartWithWindow(framework::CGameDrawThread* self, void* /*edx*/, void* window) {
    return self->CGameDrawThread::StartWithWindow(window);
}

std::uint32_t framework::CGameDrawThread::StartWithWindow(void* window_) {
    window = window_;
    return Start();
}

// Purpose: the draw thread's start-up: creates its drawer and initializes
// it for the game window (on failure, cleans up and passes the error on).
void __fastcall DirectX_CGameDrawThread_OnStart(framework::CGameDrawThread* self, void* /*edx*/) {
    self->CGameDrawThread::OnStart();
}

void framework::CGameDrawThread::OnStart() {
    S3RE_CALL(kGameThreadOnStart, DirectX_CGameThread_OnStart)(this, nullptr);
    CreateAndInitializeDrawer(this);
}

// Purpose: the draw thread's shutdown: shuts the drawer down and deletes it.
void __fastcall DirectX_CGameDrawThread_OnExit(framework::CGameDrawThread* self, void* /*edx*/) {
    self->CGameDrawThread::OnExit();
}

void framework::CGameDrawThread::OnExit() {
    if (drawer == nullptr) {
        return;
    }
    drawer->Virtual().Shutdown();
    if (drawer != nullptr) {
        drawer->Virtual().DeletingDestructor(1);
    }
    drawer = nullptr;
    S3RE_CALL(kGameThreadOnExit, DirectX_CGameThread_OnExit)(this, nullptr);
}

// Purpose: one step of the draw thread: draws a frame (completely when a
// full redraw was asked for); a frame interrupted because the game lost
// the screen is dropped.
std::uint32_t __fastcall DirectX_CGameDrawThread_Step(framework::CGameDrawThread* self, void* /*edx*/) {
    return self->CGameDrawThread::Step();
}

std::uint32_t framework::CGameDrawThread::Step() {
    ++frames;
    std::uint32_t result = 0;
    void* caught = nullptr;
    if (DrawFrameGuarded(this, &result, &caught)) {
        return result;
    }
    if (caught != nullptr) {
        msvc6::DeleteCaughtException(caught);
    }
    return kStepContinuation;
}

// Purpose: when the application is activated or deactivated: the next
// frame is drawn completely.
std::uint32_t __fastcall DirectX_CGameDrawThread_OnActivate(framework::CGameDrawThread* self, void* /*edx*/, std::uint32_t active) {
    return self->CGameDrawThread::OnActivate(active);
}

std::uint32_t framework::CGameDrawThread::OnActivate(std::uint32_t active_) {
    full_redraw = 1;
    return S3RE_CALL(kGameThreadOnActivate, DirectX_CGameThread_OnActivate)(this, nullptr, active_);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: a thread image (random bytes; its vtable a recording fake whose
// slots 12 and 13 may throw, slot 12 may set the drawer), a fake drawer
// (slots 0, 7 and 8 recording; slot 8 may clear +0x44), the callees as
// recording stubs; g_app null or a fake application with a vbtable;
// g_drawThread compared. Thrown game exceptions (a fake object with a
// recording deleting destructor; throw infos CAppNotActiveException*,
// CTimeout* and Win32::CHResult*) are caught by the test and compared.
// ---------------------------------------------------------------------------

namespace {


struct Script {
    test::Rng rng{0};
    std::vector<std::uint32_t> log;
    std::uint32_t base = 0;
    std::uint32_t throwSlot = 0xffffffffu;  // vtable slot (12 or 13) that throws
    std::uintptr_t throwInfo = 0;
    bool createSetsDrawer = true;
    bool shutdownClearsDrawer = false;
    void* thrownObject = nullptr;
    CGameDrawThread* thread = nullptr;
    void* drawer = nullptr;
};
Script* g_script = nullptr;

std::uint32_t Rel(const void* p) { return reinterpret_cast<std::uint32_t>(p) - g_script->base; }

void MaybeThrow(std::uint32_t slot) {
    if (g_script->throwSlot != slot) {
        return;
    }
    // Thrown from a frame that records its unwinding: OnStart's catch
    // block (the drawer's delete) must come after it.
    test::ThrowUnwinding(
        [] {
            void* object = g_script->thrownObject;
            msvc6::ThrowObject(&object, g_script->throwInfo);
        },
        [] { g_script->log.push_back(0x0f1u); });
}

template <std::uint32_t Slot>
std::uint32_t __fastcall FakeSlot0(void* self, void*) {
    g_script->log.insert(g_script->log.end(), {0x5100u + Slot, Rel(self)});
    if (Slot == kSlotCreateDrawer && g_script->createSetsDrawer) {
        g_script->thread->drawer = static_cast<framework::CGameDrawer*>(g_script->drawer);
    }
    if (Slot == 0x100 + kDrawerSlotShutdown && g_script->shutdownClearsDrawer) {  // noqa-style: fake slot ids
        g_script->thread->drawer = nullptr;
    }
    MaybeThrow(Slot);
    return g_script->rng.Next32();
}

template <std::uint32_t Slot>
std::uint32_t __fastcall FakeSlot1(void* self, void*, std::uint32_t argument) {
    g_script->log.insert(g_script->log.end(), {0x5100u + Slot, Rel(self), argument});
    MaybeThrow(Slot);
    return g_script->rng.Next32();
}

struct Fixture {
    msvc6::ObjectBytes<CGameDrawThread> thread;
    std::uint8_t threadRest[0x30];
    const void* drawerVtable;      // the fake drawer object
    std::uint8_t drawerRest[0x40];
    const void* exceptionVtable;   // the fake thrown object
    std::uint8_t app[0x10];        // a fake application: +4 its vbtable pointer
    std::int32_t appVbtable[2];
};

enum class Target { Start, GameOnActivate, Construct, Destroy, StartWithWindow, OnStart, OnExit, Step, OnActivate };

struct Functions {
    ThreadFn start;
    ThreadArgFn gameOnActivate;
    ConstructFn construct;
    decltype(&DirectX_CGameDrawThread_Destroy) destroy;
    StartWithWindowFn startWithWindow;
    decltype(&DirectX_CGameDrawThread_OnStart) onStart;
    decltype(&DirectX_CGameDrawThread_OnExit) onExit;
    decltype(&DirectX_CGameDrawThread_Step) step;
    decltype(&DirectX_CGameDrawThread_OnActivate) onActivate;
};

struct Case {
    Fixture fixture;
    std::uint64_t seed;
    std::uint32_t argument;
    bool hasApp;
    bool hasDrawer;
    Script plan;
};

struct Outcome {
    std::uint32_t eax = 0;
    Fixture fixture;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    test::CaughtException caught;
    std::uint32_t drawThread = 0;
};

struct Guarded {
    const Functions* f;
    Target target;
    CGameDrawThread* thread;
    std::uint32_t argument;
};

std::uint32_t CallTarget(const Guarded* g) {
    CGameDrawThread* const self = g->thread;
    switch (g->target) {
        case Target::Start: return g->f->start(self, nullptr);
        case Target::GameOnActivate: return g->f->gameOnActivate(self, nullptr, g->argument) & 0xff;
        case Target::Construct: return Rel(g->f->construct(self, nullptr));
        case Target::Destroy: g->f->destroy(self, nullptr); return 0u;
        case Target::StartWithWindow:
            return g->f->startWithWindow(self, nullptr, reinterpret_cast<void*>(g->argument));
        case Target::OnStart: return (g->f->onStart(self, nullptr), 0u);
        case Target::OnExit: return (g->f->onExit(self, nullptr), 0u);
        case Target::Step: return g->f->step(self, nullptr);
        case Target::OnActivate: return g->f->onActivate(self, nullptr, g->argument);
    }
    return 0;
}

void GuardedCall(const Guarded* g, std::uint32_t* eax, test::CaughtException* caught) {
    __try {
        *eax = CallTarget(g);
    } __except (test::CatchGameException(GetExceptionInformation(), caught)) {
    }
}

std::uint32_t __fastcall FakeExceptionDelete(void* self, void*, std::uint32_t flags) {
    g_script->log.insert(g_script->log.end(), {0xe0de1u, Rel(self), flags});
    return 0;
}

Outcome Run(const Case& c, Target target, const Functions& f) {
    Outcome out;
    Script script = c.plan;
    script.rng = test::Rng(c.seed);
    g_script = &script;
    out.fixture = c.fixture;
    Fixture& fx = out.fixture;
    script.base = reinterpret_cast<std::uint32_t>(&fx);
    script.thread = fx.thread.get();
    script.drawer = &fx.drawerVtable;
    script.thrownObject = &fx.exceptionVtable;

    static void* threadVtable[16] = {};
    for (void*& slot : threadVtable) {
        slot = nullptr;
    }
    threadVtable[kSlotCreateDrawer] = reinterpret_cast<void*>(&FakeSlot0<kSlotCreateDrawer>);
    threadVtable[kSlotDraw] = reinterpret_cast<void*>(&FakeSlot1<kSlotDraw>);
    static void* drawerVtable[16] = {};
    drawerVtable[kSlotDelete] = reinterpret_cast<void*>(&FakeSlot1<0x100 + kSlotDelete>);
    drawerVtable[kDrawerSlotInitialize] = reinterpret_cast<void*>(&FakeSlot1<0x100 + kDrawerSlotInitialize>);
    drawerVtable[kDrawerSlotShutdown] = reinterpret_cast<void*>(&FakeSlot0<0x100 + kDrawerSlotShutdown>);
    static void* exceptionVtable[1] = {reinterpret_cast<void*>(&FakeExceptionDelete)};
    if (target != Target::Construct && target != Target::Destroy) {
        msvc6::StoreVtableWord(fx.thread.get(), static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(threadVtable)));
    }
    fx.drawerVtable = drawerVtable;
    fx.exceptionVtable = exceptionVtable;
    fx.thread->drawer = c.hasDrawer ? reinterpret_cast<framework::CGameDrawer*>(&fx.drawerVtable) : nullptr;
    const std::int32_t* vbtable = fx.appVbtable;
    std::memcpy(fx.app + 4, &vbtable, 4);

    framework::CApplication* const savedApp = g_app.get();
    void* const savedDrawThread = g_drawThread;
    g_app = test::AnyPointer(c.hasApp ? fx.app : nullptr);
    g_drawThread = reinterpret_cast<void*>(0x0d7a3d00);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(&fx));
        auto value = [&](CGameData*, std::uint32_t, const std::uint32_t*) { return script.rng.Next32(); };
        stubs.Install<1, kThreadStart>(value);
        auto self = [&](CGameData*, std::uint32_t object, const std::uint32_t*) { return object + script.base; };
        stubs.Install<0, kEventConstruct>(self);
        stubs.Install<4, kEventCreate>(value);
        stubs.Install<0, kSectionConstruct>(self);
        stubs.Install<0, kHandleClose>(value);
        stubs.Install<0, kGameThreadOnStart>(value);
        stubs.Install<0, kGameThreadOnExit>(value);
        if (target == Target::StartWithWindow) {
            stubs.Install<0, kGameThreadStart>(value);
        }
        if (target == Target::OnActivate) {
            stubs.Install<1, kGameThreadOnActivate>(value);
        }
        const Guarded g{&f, target, fx.thread.get(), c.argument};
        GuardedCall(&g, &out.eax, &out.caught);
        out.calls = stubs.Take();
    }
    for (test::StubCall& call : out.calls) {
        if (call.callee == kThreadStart && call.args[0] != 0) {
            call.args[0] -= script.base;
        }
    }
    out.drawThread = g_drawThread.get() == fx.thread.get() ? 1 : reinterpret_cast<std::uint32_t>(g_drawThread.get());
    g_app = savedApp;
    g_drawThread = savedDrawThread;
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
    // Pointers back to fixture-independent values.
    auto unpoint = [&](auto*& p) {
        const auto value = reinterpret_cast<std::uint32_t>(p);
        if (value - script.base < sizeof(Fixture)) {
            p = reinterpret_cast<std::remove_reference_t<decltype(p)>>(0xf1000000u + (value - script.base));
        }
    };
    unpoint(fx.thread->drawer);
    if (msvc6::VtableWord(fx.thread.get()) == static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(threadVtable))) {
        msvc6::StoreVtableWord(fx.thread.get(), 0);
    }
    fx.drawerVtable = nullptr;
    fx.exceptionVtable = nullptr;
    std::memset(fx.app + 4, 0, 4);
    out.log = script.log;
    g_script = nullptr;
    return out;
}

Case MakeCase(test::Rng& rng, Target target) {
    Case c;
    rng.Fill(&c.fixture, sizeof(c.fixture));
    c.seed = rng.Next64();
    c.argument = rng.Chance(1, 2) ? rng.Below(2) : rng.Next32();
    c.hasApp = rng.Chance(3, 4);
    c.hasDrawer = rng.Chance(2, 3);
    c.fixture.appVbtable[1] = rng.Range(-8, 64);
    if (target == Target::Destroy) {  // what ~CGameThread's bases look at (their own tests: win32_thread_destructors.cpp)
        c.fixture.thread->state = 0;
        c.fixture.thread->bag = nullptr;
        c.fixture.thread->event = nullptr;
        c.fixture.thread->section = nullptr;
    }
    c.plan.createSetsDrawer = rng.Chance(3, 4);
    c.plan.shutdownClearsDrawer = rng.Chance(1, 4);
    if (rng.Chance(1, 3)) {
        c.plan.throwSlot = target == Target::Step ? kSlotDraw
                                                  : (rng.Chance(1, 2) ? kSlotCreateDrawer : 0x100 + kDrawerSlotInitialize);
        static const std::uintptr_t kInfos[] = {throw_info::kAppNotActiveException, throw_info::kCTimeoutPointer,
                                                    throw_info::kCHResultPointer};
        c.plan.throwInfo = kInfos[rng.Below(3)];
    }
    return c;
}

const Functions kOurs{DirectX_CGameThread_Start,        DirectX_CGameThread_OnActivate,
                          DirectX_CGameDrawThread_Construct, test::AnyFunction(DirectX_CGameDrawThread_Destroy),
                          DirectX_CGameDrawThread_StartWithWindow, test::AnyFunction(DirectX_CGameDrawThread_OnStart),
                          test::AnyFunction(DirectX_CGameDrawThread_OnExit),     DirectX_CGameDrawThread_Step,
                          DirectX_CGameDrawThread_OnActivate};

void Compare(test::Context& ctx, Target target, const Functions& f, int cases) {
    const Functions originals{Original_DirectX_CGameThread_Start,           Original_DirectX_CGameThread_OnActivate,
                              Original_DirectX_CGameDrawThread_Construct,   test::AnyFunction(Original_DirectX_CGameDrawThread_Destroy),
                              Original_DirectX_CGameDrawThread_StartWithWindow, test::AnyFunction(Original_DirectX_CGameDrawThread_OnStart),
                              test::AnyFunction(Original_DirectX_CGameDrawThread_OnExit),      Original_DirectX_CGameDrawThread_Step,
                              Original_DirectX_CGameDrawThread_OnActivate};
    for (int i = 0; i < cases; ++i) {
        const Case c = MakeCase(ctx.rng(), target);
        const Outcome expected = Run(c, target, originals);
        const Outcome actual = Run(c, target, f);
        // (OnExit without a drawer leaves the caller's EAX; not compared then)
        const bool eaxDefined = target != Target::OnExit || c.hasDrawer;
        bool same = !eaxDefined || S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same &= S3RE_EXPECT_MEM_EQ(&expected.fixture, &actual.fixture, sizeof(Fixture));
        same &= S3RE_EXPECT(expected.log == actual.log);
        same &= S3RE_EXPECT(expected.calls == actual.calls);
        same &= S3RE_EXPECT(expected.caught == actual.caught);
        same &= S3RE_EXPECT_EQ(expected.drawThread, actual.drawThread);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (target %d)", i, static_cast<int>(target));
            return;
        }
    }
}

// Wrong: the full redraw flag is cleared also when the frame was dropped.
std::uint32_t __fastcall WrongStep(CGameDrawThread* self, void* edx) {
    const std::uint32_t result = DirectX_CGameDrawThread_Step(reinterpret_cast<framework::CGameDrawThread*>(self), edx);
    AsThread(self)->full_redraw = 0;
    return result;
}

// Wrong: the cleanup also clears the drawer pointer.
std::uint32_t __fastcall WrongOnStart(CGameDrawThread* self, void* edx) {
    struct Guard {
        static int Filter(CGameDrawThread* thread) {
            thread->drawer = nullptr;
            return EXCEPTION_CONTINUE_SEARCH;
        }
    };
    __try {
        return (DirectX_CGameDrawThread_OnStart(reinterpret_cast<framework::CGameDrawThread*>(self), edx), 0u);
    } __except (Guard::Filter(AsThread(self))) {
    }
    return 0;
}

}  // namespace

S3RE_TEST(DirectX_CGameThread_Start_MatchesOriginal) { Compare(ctx, Target::Start, kOurs, 300); }
S3RE_TEST(DirectX_CGameThread_OnActivate_MatchesOriginal) { Compare(ctx, Target::GameOnActivate, kOurs, 300); }
S3RE_TEST(DirectX_CGameDrawThread_Construct_MatchesOriginal) { Compare(ctx, Target::Construct, kOurs, 200); }
S3RE_TEST(DirectX_CGameDrawThread_Destroy_MatchesOriginal) { Compare(ctx, Target::Destroy, kOurs, 200); }
S3RE_TEST(DirectX_CGameDrawThread_StartWithWindow_MatchesOriginal) {
    Compare(ctx, Target::StartWithWindow, kOurs, 200);
}
S3RE_TEST(DirectX_CGameDrawThread_OnStart_MatchesOriginal) { Compare(ctx, Target::OnStart, kOurs, 1000); }
S3RE_TEST(DirectX_CGameDrawThread_OnStart_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Functions wrong = kOurs;
    wrong.onStart = test::AnyFunction(&WrongOnStart);
    Compare(probe, Target::OnStart, wrong, 1000);
    S3RE_EXPECT(probe.failures() > 0);
}
S3RE_TEST(DirectX_CGameDrawThread_OnExit_MatchesOriginal) { Compare(ctx, Target::OnExit, kOurs, 500); }
S3RE_TEST(DirectX_CGameDrawThread_Step_MatchesOriginal) { Compare(ctx, Target::Step, kOurs, 1000); }
S3RE_TEST(DirectX_CGameDrawThread_Step_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Functions wrong = kOurs;
    wrong.step = &WrongStep;
    Compare(probe, Target::Step, wrong, 1000);
    S3RE_EXPECT(probe.failures() > 0);
}
S3RE_TEST(DirectX_CGameDrawThread_OnActivate_MatchesOriginal) { Compare(ctx, Target::OnActivate, kOurs, 300); }
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

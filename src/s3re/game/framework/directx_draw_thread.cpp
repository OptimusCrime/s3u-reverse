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
#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/framework/thread_layout.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_class.h"
#include "system/compiler.h"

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
void __fastcall DirectX_CGameThread_OnActivate(framework::CGameThread* self, void* edx, std::uint32_t active);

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

constexpr std::uint32_t kDrawerCheckLine = 506;                  // Gamebase.cpp, the lpDrawer check

// Virtual slots (indexes).
constexpr std::uint32_t kSlotDelete = 0;          // scalar deleting destructor (1)
constexpr std::uint32_t kSlotCreateDrawer = 12;   // CGameDrawThread
constexpr std::uint32_t kSlotDraw = 13;           // CGameDrawThread (full redraw)
constexpr std::uint32_t kDrawerSlotInitialize = 7;   // CGameDrawer (window)
constexpr std::uint32_t kDrawerSlotShutdown = 8;     // CGameDrawer

constexpr char kAppNotActiveName[] = ".PAVCAppNotActiveException@DirectX@@";
const msvc6::rtti::TypeDescriptor* const& kAppNotActiveDescriptor = type_descriptor::kCAppNotActiveExceptionPointer;

using framework::CGameDrawThread;

using MemberFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Member1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t argument);

CGameDrawThread* AsThread(framework::CGameDrawThread* self) { return self; }

// CGameDrawThread as its hooked constructor builds it: with the class's own
// vtable (CreateDrawer and Draw are pure), so this class's isn't stored.
struct S3RE_NO_VTABLE GameDrawThreadPart : CGameDrawThread {
    framework::CGameDrawer* CreateDrawer() override { return nullptr; }
    std::uint32_t Draw(std::uint32_t) override { return 0; }
};

// 0x5b6641: catch (...) { delete drawer; CGameThread::OnExit; throw; }.
void CleanUpFailedStart(CGameDrawThread* thread) {
    delete thread->drawer;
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
            result = thread->drawer->Initialize(thread->window);
        },
        [&] { CleanUpFailedStart(thread); });
    return result;
}

int AppNotActiveFilter(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(record, kAppNotActiveDescriptor, kAppNotActiveName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

// 0x5b66d7..0x5b66da, Step's try block: true when it ended normally.
bool DrawFrameGuarded(CGameDrawThread* thread, framework::CException** caught) {
    S3RE_TRY_CATCH {
        thread->Draw(thread->full_redraw);
        thread->full_redraw = 0;
        return true;
    } S3RE_CATCH(AppNotActiveFilter(S3RE_THROWN, caught)) {
        return false;
    } S3RE_CATCH_END
}

}  // namespace

std::uint32_t __fastcall DirectX_CGameThread_Start(framework::CGameThread* self, void* edx);
void __fastcall DirectX_CGameThread_OnActivate(framework::CGameThread* self, void* edx, std::uint32_t active);
s3re::game::framework::CGameDrawThread* __fastcall DirectX_CGameDrawThread_Construct(s3re::game::framework::CGameDrawThread* self, void* edx);
void __fastcall DirectX_CGameDrawThread_Destroy(s3re::game::framework::CWin32Handle* handle, void* edx);
std::uint32_t __fastcall DirectX_CGameDrawThread_StartWithWindow(framework::CGameDrawThread* self, void* edx, void* window);
void __fastcall DirectX_CGameDrawThread_OnStart(framework::CGameDrawThread* self, void* edx);
void __fastcall DirectX_CGameDrawThread_OnExit(framework::CGameDrawThread* self, void* edx);
void __fastcall DirectX_CGameDrawThread_Step(framework::CGameDrawThread* self, void* edx);
void __fastcall DirectX_CGameDrawThread_OnActivate(framework::CGameDrawThread* self, void* edx, std::uint32_t active);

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
        parent = app;
    }

    return self->CThread::Start(parent);
}

// Purpose: records whether the application is active (the game threads
// pause while it is not).
void __fastcall DirectX_CGameThread_OnActivate(framework::CGameThread* self, void* /*edx*/, std::uint32_t active) {
    self->CGameThread::OnActivate(active);
}

void framework::CGameThread::OnActivate(std::uint32_t active_) {
    active = static_cast<std::uint8_t>(active_);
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
    drawer->Shutdown();
    delete drawer;
    drawer = nullptr;
    S3RE_CALL(kGameThreadOnExit, DirectX_CGameThread_OnExit)(this, nullptr);
}

// Purpose: one step of the draw thread: draws a frame (completely when a
// full redraw was asked for); a frame interrupted because the game lost
// the screen is dropped.
void __fastcall DirectX_CGameDrawThread_Step(framework::CGameDrawThread* self, void* /*edx*/) {
    self->CGameDrawThread::Step();
}

void framework::CGameDrawThread::Step() {
    ++frames;
    framework::CException* caught = nullptr;
    if (DrawFrameGuarded(this, &caught)) {
        return;
    }
    if (caught != nullptr) {
        msvc6::DeleteCaughtException(caught);
    }
}

// Purpose: when the application is activated or deactivated: the next
// frame is drawn completely.
void __fastcall DirectX_CGameDrawThread_OnActivate(framework::CGameDrawThread* self, void* /*edx*/, std::uint32_t active) {
    self->CGameDrawThread::OnActivate(active);
}

void framework::CGameDrawThread::OnActivate(std::uint32_t active_) {
    full_redraw = 1;
    S3RE_CALL(kGameThreadOnActivate, DirectX_CGameThread_OnActivate)(this, nullptr, active_);
}

}  // namespace s3re::game

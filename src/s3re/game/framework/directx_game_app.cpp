// Members of the game's application classes DirectX::CGameApp and
// DirectX::CGameAppDraw (DirectX\Gamebase.cpp and the code before it; RTTI
// names). Both derive (through DirectX::CApplication, Win32::CWindowedApp,
// Win32::CApplication) from the thread class Win32::CThread as a virtual
// base; the thread slots (OnStart, OnExit) get `this` = the CThread part,
// 0x40 bytes into a CGameApp and 0x48 into a CGameAppDraw (re/directx_framework.md).
//
// CGameApp (offsets from the object's start): +0 the primary vtable (slot
// 2 SetActive, 3 StopThreads, 4 Initialize, 5 Shutdown), +0x1c the active
// flag (DirectX::CApplication), +0x20 the CWin32WaitableBag<CGameThread>
// with its WCPtrSList of game threads at +0x24 (last link +0x2c, count
// +0x30). CGameAppDraw adds +0x3c the main window and +0x40 "the window is
// the application's own" (set by Initialize from slot 6; Shutdown then
// destroys and deletes it).
//
// DirectX::CGameApp::OnStart (0x005b5510, thread slot 4; `this` = the
//   thread part, the object at this - 0x40): DirectX::CApplication::OnStart
//   (0x5b8d40, this - 0x1c), then primary slot 4 (Initialize). EAX:
//   Initialize's.
// DirectX::CGameApp::OnExit (0x005b5530, thread slot 6): primary slot 5
//   (Shutdown), then DirectX::CApplication::OnExit (0x5b8fb0, folded into
//   the CoUninitialize import thunk) on this - 0x1c. EAX: CoUninitialize's.
// DirectX::CGameApp::Initialize (0x005b5550, primary slot 4): every thread
//   of the list gets CGameThread::SetActive(IsActive()) (0x5b64b0 /
//   0x5b8c40), in list order. EAX: the walk's last iterator result (0).
// DirectX::CGameApp::Shutdown (0x005b5610, primary slot 5): primary slot 3
//   (StopThreads), tail call.
// DirectX::CGameApp::SetActive (0x005b5620, primary slot 2): (active) ret
//   4: CGameThread::SetActive(active) on every thread, then
//   DirectX::CApplication::SetActive(active) (0x5b8c30). EAX: that's.
// DirectX::CGameApp::AddThread (0x005b56e0): (CGameThread* thread) ret 4:
//   a new list link for the thread (base_new_link 0x463b50), appended
//   (WCIsvList::insert 0x60b430, then the list's last link = it; without a
//   link the library's error hook 0x59f200), then the thread gets
//   SetActive(IsActive()). EAX: SetActive's.
// DirectX::CGameAppDraw::OnStart (0x005b5a30, thread slot 4; `this` = the
//   thread part, 0x48 in): the byte 8 before it (+0x40, the owns-window
//   flag) = 0, then CGameApp::OnStart with this - 8 (a jmp).
// DirectX::CGameAppDraw::Shutdown (0x005b5cb0, primary slot 5):
//   CGameApp::Shutdown; then if the window is the application's own (+0x40
//   != 0) and there is one (+0x3c): CWindowBase::Destroy (0x60fbf0, DestroyWindow), its
//   deleting destructor (slot 0 with 1), +0x3c = 0, +0x40 = 1. EAX: not
//   used (OnExit goes on with CoUninitialize).
// DirectX::CGameApp::StopThreads (0x005b5730, primary slot 3): a
//   WCValListIterBase over the threads (0x5b7d10, then vtable 0x65c940);
//   nothing while it already runs (the flag 0x7e8c08, set meanwhile). With
//   threads: RequestQuit (0x5b6490) on each; the iterator reset; each
//   thread's slot 0 (Wait) with DirectX::GetTimeout(0) and 1, a CTimeout*
//   thrown by the wait caught (DebugLog "GAMEBASE: Suppressing Timeout error
//   during thread shutdown", the exception deleted); then while the list has
//   a last link: get(0), the list's slot 1 frees the link, and the thread is
//   deleted (its +4 part's slot 0 with 1) unless it still runs (bit 2 of
//   +0x18: DebugLog "GAMEBASE: Leaving dangling thread behind"); then
//   clearAndDestroy. EAX: not used (OnClose and Shutdown drop it).
// DirectX::CGameAppDraw::Initialize (0x005b5a40, primary slot 4): without a
//   main window (+0x3c), slot 6 (GetMainWindow(&ownsWindow +0x40)) makes
//   one; none: ThrowOutOfMemory("lpMainWindow", Gamebase.cpp, 193)
//   (0x610960). The draw thread from slot 7; none: the same with
//   "lpDrawThread", line 197. If the window is the application's own, it is
//   created (its slot 1) with the title "another finest directx game by
//   volker und dirk ..." (0x79dee4; through two temporaries, the allocator
//   bytes uninitialized stack bytes, all freed). Then CWindowBase::Show
//   (0x60fe40), the draw thread's slot 11 (StartWithWindow) with the HWND
//   (Folded_GetMember4 0x618250), AddThread (0x5b56e0) and
//   CGameApp::Initialize (0x5b5550). EAX: Initialize's.
//
// The walks build a WCPtrSListIter<CGameThread> on the stack as the
// compiler inlines its constructor (vtable 0x65c938, the list or null when
// the bag would be null, no current link, state 1) and advance it with
// WCIsvSListIter::operator+= (0x60b5f0); the current element without a
// list or link is null after the library's error hook (0x59f200).

#include "system/program.h"
#include "watcom/isv_slist.h"
#include "game/framework/directx_game_app_layout.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/framework/thread_layout.h"
#include "watcom/error_hook.h"
#include "watcom/value_slist_iter.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct SLink;
struct IsvSList;
struct IsvSListIter;
struct SkipListIterBase;
SLink* __fastcall WCIsvSListIter_Advance(IsvSListIter* self, void* /*edx*/,
                                         std::int32_t steps);  // ../watcom/isv_slist.cpp
SLink* __fastcall WCPtrListBase_NewLink(IsvSList* self, void* /*edx*/,
                                        void* const* value);  // ../watcom/isv_slist.cpp
SLink* __fastcall WCIsvSListBase_Get(IsvSList* self, void* /*edx*/, std::int32_t index);  // ../watcom/isv_slist.cpp
}  // namespace s3re::watcom

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void ImportThunk_5b8fb0();  // ../msvc6/import_thunks.cpp (also DirectX::CApplication::OnExit)
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowTimeout(const char* text, const char* file, std::int32_t line);  // framework/win32_throwers.cpp
std::uint32_t __fastcall DirectX_CApplication_IsActive(const s3re::game::framework::CDirectXApplication* self, void* /*edx*/);  // framework/directx_com_start.cpp
void NoOp();                                                                       // ai/ai_constant_slots.cpp
void __fastcall DirectX_CApplication_OnStart(framework::ThreadOverrideThis<framework::CDirectXApplication>* self,
                                             void* /*edx*/);  // framework/directx_com_start.cpp
std::uint32_t __fastcall DirectX_CApplication_SetActive(s3re::game::framework::CDirectXApplication* self, void* /*edx*/,
                                                        std::uint32_t active);  // framework/directx_com_start.cpp
std::uint32_t __fastcall WCIsvList_Insert(s3re::watcom::IsvSList* self, void* /*edx*/,
                                          s3re::watcom::SLink* node);                        // framework/framework_small.cpp
std::uint32_t __fastcall DirectX_GetTimeout(std::uint32_t kind);                      // framework/win32_app_members.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);                   // framework/win32_errors.cpp

namespace {

using framework::CGameAppDraw;

// A WCPtrSList link: next, the element.
using Link = watcom::SLink;

constexpr std::uintptr_t kApplicationOnStart = 0x005b8d40;  // DirectX::CApplication::OnStart
constexpr std::uintptr_t kApplicationOnExit = 0x005b8fb0;   // DirectX::CApplication::OnExit (jmp [CoUninitialize])
constexpr std::uintptr_t kApplicationSetActive = 0x005b8c30;
constexpr std::uintptr_t kApplicationIsActive = 0x005b8c40;
constexpr std::uintptr_t kThreadSetActive = 0x005b64b0;     // DirectX::CGameThread::SetActive
constexpr std::uintptr_t kGameAppOnStart = 0x005b5510;
constexpr std::uintptr_t kGameAppShutdown = 0x005b5610;
constexpr std::uintptr_t kWindowDestroy = 0x0060fbf0;       // Win32::CWindowBase::Destroy (DestroyWindow)
constexpr std::uintptr_t kListNewLink = 0x00463b50;         // WCPtrListBase::base_new_link
constexpr std::uintptr_t kErrorHook = 0x0059f200;           // the Watcom containers' (empty) error hook

constexpr std::uint32_t kThreadPartOffset = 0x40;     // the CThread part in a CGameApp
constexpr std::uint32_t kDrawExtraOffset = 8;         // CGameAppDraw's thread part is 8 bytes further in
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (fastcall text, file; line)
constexpr std::uintptr_t kWindowShow = 0x0060fe40;        // Win32::CWindowBase::Show
constexpr std::uintptr_t kWindowHandle = 0x00618250;      // Folded_GetMember4 (the HWND at +4)
constexpr std::uintptr_t kGameAppAddThread = 0x005b56e0;
constexpr std::uintptr_t kGameAppInitialize = 0x005b5550;
constexpr std::int32_t kLineMainWindow = 193;
constexpr std::int32_t kLineDrawThread = 197;
constexpr std::uintptr_t kThreadRequestQuit = 0x005b6490;    // DirectX::CGameThread::RequestQuit
constexpr std::uintptr_t kGetTimeout = 0x005b8c10;           // DirectX::GetTimeout (ECX kind)
constexpr std::uintptr_t kListGet = 0x0060b500;              // WCIsvSListBase::get
constexpr std::uintptr_t kListClearAndDestroy = 0x0060b560;
constexpr std::uint32_t kStopTimeoutKind = 0;     // GetTimeout(0): 25 s (INFINITE with -debug)
constexpr std::uint8_t kThreadRunning = 4;        // bit 2 of a thread's +0x18
constexpr char kTimeoutPointerName[] = ".PAVCTimeout@Win32@@";

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Arg1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

std::uint8_t* Bytes(void* p) { return static_cast<std::uint8_t*>(p); }

std::uint32_t IsActive(framework::CGameApp* app) {
    return S3RE_CALL(kApplicationIsActive, DirectX_CApplication_IsActive)(app, nullptr);
}
std::uint32_t SetThreadActive(framework::CGameThread* thread, std::uint32_t active) {
    return thread->SetActive(active);
}

using ThreadIter = watcom::WCPtrSListIter<framework::CGameThread>;

// The application's threads, as the walks take them.
watcom::IsvSList* ThreadList(framework::CGameApp* app) {
    return &app->threads;
}

}  // namespace

using ThreadPartFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using AppArgFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

void __fastcall DirectX_CGameApp_OnStart(framework::ThreadOverrideThis<framework::CGameApp>* self, void* edx);
void __fastcall DirectX_CGameApp_OnExit(framework::ThreadOverrideThis<framework::CGameApp>* self, void* edx);
std::uint32_t __fastcall DirectX_CGameApp_Initialize(framework::CGameApp* self, void* edx);
std::uint32_t __fastcall DirectX_CGameApp_Shutdown(framework::CGameApp* self, void* edx);
std::uint32_t __fastcall DirectX_CGameApp_SetActive(framework::CGameApp* self, void* edx, std::uint32_t active);
std::uint32_t __fastcall DirectX_CGameApp_AddThread(framework::CGameApp* self, void* edx, s3re::game::framework::CGameThread* thread);
void __fastcall DirectX_CGameAppDraw_OnStart(framework::ThreadOverrideThis<framework::CGameAppDraw>* self, void* edx);
std::uint32_t __fastcall DirectX_CGameAppDraw_Shutdown(s3re::game::framework::CGameAppDraw* self, void* edx);
std::uint32_t __fastcall DirectX_CGameAppDraw_Initialize(s3re::game::framework::CGameAppDraw* self, void* edx);
std::uint32_t __fastcall DirectX_CGameApp_StopThreads(framework::CGameApp* self, void* edx);

S3RE_HOOK(0x005b5510, DirectX_CGameApp_OnStart, decltype(&DirectX_CGameApp_OnStart), Original_DirectX_CGameApp_OnStart,
          DirectX_CGameApp_OnStart);
S3RE_HOOK(0x005b5530, DirectX_CGameApp_OnExit, decltype(&DirectX_CGameApp_OnExit), Original_DirectX_CGameApp_OnExit,
          DirectX_CGameApp_OnExit);
S3RE_HOOK(0x005b5550, DirectX_CGameApp_Initialize, decltype(&DirectX_CGameApp_Initialize), Original_DirectX_CGameApp_Initialize,
          DirectX_CGameApp_Initialize);
using AppMemberFn = decltype(&DirectX_CGameApp_Shutdown);
S3RE_HOOK(0x005b5610, DirectX_CGameApp_Shutdown, AppMemberFn, Original_DirectX_CGameApp_Shutdown,
          DirectX_CGameApp_Shutdown);
S3RE_HOOK(0x005b5620, DirectX_CGameApp_SetActive, decltype(&DirectX_CGameApp_SetActive), Original_DirectX_CGameApp_SetActive,
          DirectX_CGameApp_SetActive);
S3RE_HOOK(0x005b56e0, DirectX_CGameApp_AddThread, decltype(&DirectX_CGameApp_AddThread), Original_DirectX_CGameApp_AddThread,
          DirectX_CGameApp_AddThread);
S3RE_HOOK(0x005b5a30, DirectX_CGameAppDraw_OnStart, decltype(&DirectX_CGameAppDraw_OnStart), Original_DirectX_CGameAppDraw_OnStart,
          DirectX_CGameAppDraw_OnStart);
S3RE_HOOK(0x005b5cb0, DirectX_CGameAppDraw_Shutdown, decltype(&DirectX_CGameAppDraw_Shutdown), Original_DirectX_CGameAppDraw_Shutdown,
          DirectX_CGameAppDraw_Shutdown);
S3RE_HOOK(0x005b5730, DirectX_CGameApp_StopThreads, decltype(&DirectX_CGameApp_StopThreads), Original_DirectX_CGameApp_StopThreads,
          DirectX_CGameApp_StopThreads);
S3RE_HOOK(0x005b5a40, DirectX_CGameAppDraw_Initialize, decltype(&DirectX_CGameAppDraw_Initialize), Original_DirectX_CGameAppDraw_Initialize,
          DirectX_CGameAppDraw_Initialize);

// Purpose: end of the application's (main) thread: COM is released. (The
// original's one instruction, jmp [CoUninitialize], is also the import's
// thunk.)
void __fastcall DirectX_CApplication_OnExit(framework::ThreadOverrideThis<framework::CDirectXApplication>* /*self*/,
                                            void* /*edx*/) {
    StopComponents();
}
S3RE_FOLDED(0x005b8fb0, msvc6::ImportThunk_5b8fb0, DirectX_CApplication_OnExit);

// Purpose: start-up of the game application's own thread (the UI thread):
// the message queue and COM, then the application's Initialize.
void __fastcall DirectX_CGameApp_OnStart(framework::ThreadOverrideThis<framework::CGameApp>* self, void* /*edx*/) {
    framework::CGameApp* const app = framework::ObjectFromThread(self);
    S3RE_CALL(kApplicationOnStart, DirectX_CApplication_OnStart)(
        framework::ThreadOverridePlace<framework::CDirectXApplication>(app), nullptr);
    app->Initialize();
}

// Purpose: end of the game application's thread: the application's
// Shutdown, then COM is released.
void __fastcall DirectX_CGameApp_OnExit(framework::ThreadOverrideThis<framework::CGameApp>* self, void* /*edx*/) {
    framework::CGameApp* const app = framework::ObjectFromThread(self);
    app->Shutdown();
    S3RE_CALL(kApplicationOnExit, DirectX_CApplication_OnExit)(
        framework::ThreadOverridePlace<framework::CDirectXApplication>(app), nullptr);
}

// Purpose: tells every game thread whether the application is active (at
// start-up).
std::uint32_t __fastcall DirectX_CGameApp_Initialize(framework::CGameApp* self, void* /*edx*/) {
    ThreadIter iterator(ThreadList(self));
    while (iterator.Advance(1) != nullptr) {
        framework::CGameThread* const thread = iterator.Current();
        SetThreadActive(thread, IsActive(self));
    }
    return 0;  // (the null link that ended the walk)
}

// Purpose: shuts the game application down: stops its threads.
std::uint32_t __fastcall DirectX_CGameApp_Shutdown(framework::CGameApp* self, void* /*edx*/) {
    return self->StopThreads();
}

// Purpose: the game was (de)activated (WM_ACTIVATEAPP): every game thread
// and the application's own flag learn it.
std::uint32_t __fastcall DirectX_CGameApp_SetActive(framework::CGameApp* self, void* /*edx*/, std::uint32_t active) {
    ThreadIter iterator(ThreadList(self));
    while (iterator.Advance(1) != nullptr) {
        SetThreadActive(iterator.Current(), active);
    }
    return S3RE_CALL(kApplicationSetActive, DirectX_CApplication_SetActive)(self, nullptr, active);
}

// Purpose: adds a started game thread (logic, drawing, network) to the
// application's list, so that activation and shutdown reach it.
std::uint32_t __fastcall DirectX_CGameApp_AddThread(framework::CGameApp* self, void* /*edx*/, s3re::game::framework::CGameThread* thread) {
    watcom::IsvSList* const list = &self->threads;
    void* const element = thread;
    Link* const link = S3RE_CALL(kListNewLink, watcom::WCPtrListBase_NewLink)(list, nullptr, &element);
    if (link != nullptr) {
        list->Insert(link);
        list->last = link;  // (insert puts it first; the new last link makes it an append)
    } else {
        watcom::ErrorHook(list);
    }
    return SetThreadActive(thread, IsActive(self));
}

// Purpose: start-up of the drawing application's thread: no main window of
// its own yet (Initialize decides); then CGameApp's start-up.
void __fastcall DirectX_CGameAppDraw_OnStart(framework::ThreadOverrideThis<framework::CGameAppDraw>* self, void* /*edx*/) {
    CGameAppDraw* const app = framework::ObjectFromThread(self);
    app->ownsWindow = 0;  // (Initialize sets it)
    S3RE_CALL(kGameAppOnStart, DirectX_CGameApp_OnStart)(framework::ThreadOverridePlace<framework::CGameApp>(app),
                                                         nullptr);
}

// Purpose: shuts the drawing application down: stops the threads, then
// destroys and deletes the main window if it is the application's own.
std::uint32_t __fastcall DirectX_CGameAppDraw_Shutdown(s3re::game::framework::CGameAppDraw* self, void* /*edx*/) {
    const std::uint32_t eax = S3RE_CALL(kGameAppShutdown, DirectX_CGameApp_Shutdown)(self, nullptr);
    CGameAppDraw* const app = self;
    if (app->ownsWindow != 0 && app->mainWindow != nullptr) {
        app->mainWindow->Destroy();
        delete app->mainWindow;
        app->mainWindow = nullptr;
        app->ownsWindow = 1;
    }
    return eax;  // not used by the caller
}

// 0x5b57ab..0x5b5822: one thread's wait for its end under the try block;
// true when a CTimeout* was caught (it is returned in `caught`).
int StopThreadsTimeoutFilter(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(record, type_descriptor::kCTimeoutPointer,
                                                             kTimeoutPointerName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

bool WaitForThreadGuarded(ThreadIter* iterator, framework::CException** caught) {
    S3RE_TRY_CATCH {
        framework::CGameThread* const thread = iterator->Current();
        const std::uint32_t timeout = S3RE_CALL(kGetTimeout, DirectX_GetTimeout)(kStopTimeoutKind);
        thread->Wait(timeout, 1);
        return false;
    } S3RE_CATCH(StopThreadsTimeoutFilter(S3RE_THROWN, caught)) {
        return true;
    } S3RE_CATCH_END
}

// Purpose: stops every game thread (asks each to quit, waits for each, a
// wait that times out is logged and ignored) and deletes them; used when
// the game window closes and at shutdown.
std::uint32_t __fastcall DirectX_CGameApp_StopThreads(framework::CGameApp* self, void* /*edx*/) {
    framework::CGameApp* const app = self;
    watcom::WCPtrConstSListIter<framework::CGameThread> iterator(ThreadList(app));
    if (g_stoppingThreads != 0) {
        return 0;  // (EAX not used by the callers)
    }
    g_stoppingThreads = 1;
    if (app->threads.count != 0) {
        while (iterator.Advance(1) != nullptr) {
            iterator.Current()->RequestQuit();
        }
        iterator.Reset();
        while (iterator.Advance(1) != nullptr) {
            framework::CException* caught = nullptr;
            if (WaitForThreadGuarded(&iterator, &caught)) {
                GameDebugLog(texts::kSuppressingTimeout);
                if (caught != nullptr) {
                    msvc6::DeleteCaughtException(caught);
                }
            }
        }
        while (app->threads.last != nullptr) {
            auto* const link = app->threads.Get(0);
            framework::CGameThread* thread = nullptr;  // (a missing link reads +0x18 of null, as the original)
            if (link != nullptr) {
                thread = static_cast<framework::CGameThread*>(link->element);
                app->threads.DestroyLink(link);
            }
            if ((thread->state & kThreadRunning) != 0) {
                GameDebugLog(texts::kLeavingDanglingThread);
            } else if (thread != nullptr) {
                delete thread;
            }
        }
        app->threads.ClearAndDestroy();
    }
    g_stoppingThreads = 0;
    return 0;  // (EAX not used by the callers)
}

// Purpose: start-up of the drawing application: gets (and if it is its
// own, creates) the main window, shows it, starts the draw thread on it,
// and adds the thread to the application's threads.
std::uint32_t __fastcall DirectX_CGameAppDraw_Initialize(s3re::game::framework::CGameAppDraw* self, void* /*edx*/) {
    CGameAppDraw* const app = self;
    if (app->mainWindow == nullptr) {
        app->mainWindow = self->CreateMainWindow(&app->ownsWindow);
        if (app->mainWindow == nullptr) {
            S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(
                texts::kLpMainWindow.c_str(), texts::kGamebaseFile.c_str(), kLineMainWindow);
        }
    }
    framework::CGameDrawThread* const drawThread = self->GetDrawThread();
    if (drawThread == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpDrawThread.c_str(),
                                                                         texts::kGamebaseFile.c_str(), kLineDrawThread);
    }
    if (app->ownsWindow != 0) {
        const std::uint8_t allocator = 0;  // the original's are uninitialized stack bytes (all freed)
        msvc6::String title;
        framework::MakeEmpty(&title, allocator);
        framework::AssignThroughAssigns(&title, texts::kGameWindowTitle.c_str(), allocator);
        app->mainWindow->Create(&title);
        msvc6::String_Split(&title, nullptr);
        framework::EraseAndFree(&title);
    }
    app->mainWindow->Show();
    drawThread->StartWithWindow(app->mainWindow->GetHandle());
    S3RE_CALL(kGameAppAddThread, DirectX_CGameApp_AddThread)(
        self, nullptr, drawThread);
    return S3RE_CALL(kGameAppInitialize, DirectX_CGameApp_Initialize)(self, nullptr);
}

// The classes' virtual functions: the functions above, as the vtables of a
// program without S3.EXE's call them.
namespace framework {

void CDirectXApplication::OnExit() { DirectX_CApplication_OnExit(ThreadOverridePlace(this), nullptr); }

void CGameApp::OnStart() { DirectX_CGameApp_OnStart(ThreadOverridePlace(this), nullptr); }
void CGameApp::OnExit() { DirectX_CGameApp_OnExit(ThreadOverridePlace(this), nullptr); }
std::uint32_t CGameApp::SetActive(std::uint32_t nowActive) {
    return DirectX_CGameApp_SetActive(this, nullptr, nowActive);
}
std::uint32_t CGameApp::StopThreads() { return DirectX_CGameApp_StopThreads(this, nullptr); }
std::uint32_t CGameApp::Initialize() { return DirectX_CGameApp_Initialize(this, nullptr); }
std::uint32_t CGameApp::Shutdown() { return DirectX_CGameApp_Shutdown(this, nullptr); }

void CGameAppDraw::OnStart() { DirectX_CGameAppDraw_OnStart(ThreadOverridePlace(this), nullptr); }
std::uint32_t CGameAppDraw::Initialize() { return DirectX_CGameAppDraw_Initialize(this, nullptr); }
std::uint32_t CGameAppDraw::Shutdown() { return DirectX_CGameAppDraw_Shutdown(this, nullptr); }

}  // namespace framework

}  // namespace s3re::game

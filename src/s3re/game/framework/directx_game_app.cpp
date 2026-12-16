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

#include "game/framework/directx_game_app_layout.h"
#include "game/debug_log.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"
#include "game/framework/thread_layout.h"

#include <windows.h>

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
                                        const std::uint32_t* value);  // ../watcom/isv_slist.cpp
SkipListIterBase* __fastcall ListIterConstructor_5b7d10(SkipListIterBase* self, void*,
                                                        std::uint32_t list);  // ../watcom/list_iterators.cpp
SLink* __fastcall WCIsvSListBase_Get(IsvSList* self, void* /*edx*/, std::int32_t index);  // ../watcom/isv_slist.cpp
std::uint32_t __fastcall WCIsvSListBase_ClearAndDestroy(IsvSList* self, void* /*edx*/);   // ../watcom/isv_slist.cpp
}  // namespace s3re::watcom

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void ImportThunk_5b8fb0();  // ../msvc6/import_thunks.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowTimeout(const char* text, const char* file, std::int32_t line);  // framework/win32_throwers.cpp
std::uint32_t __fastcall DirectX_CApplication_IsActive(void* self, void* /*edx*/);  // framework/directx_com_start.cpp
void NoOp();                                                                       // ai/ai_constant_slots.cpp
std::uint32_t __fastcall DirectX_CApplication_OnStart(void* self, void* /*edx*/);  // framework/directx_com_start.cpp
std::uint32_t __fastcall DirectX_CApplication_SetActive(void* self, void* /*edx*/,
                                                        std::uint32_t active);  // framework/directx_com_start.cpp
std::uint32_t __fastcall WCIsvList_Insert(void* self, void* /*edx*/,
                                          std::uint32_t node);                        // framework/framework_small.cpp
std::uint32_t __fastcall Win32_CWindowBase_Destroy(s3re::game::framework::CWindowBase* self, void* /*edx*/);        // framework/win32_synchronize.cpp
std::uint32_t __fastcall DirectX_GetTimeout(std::uint32_t kind);                      // framework/win32_app_members.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file,
                                       std::int32_t line);                   // framework/win32_errors.cpp
std::uint32_t __fastcall Win32_CWindowBase_Show(s3re::game::framework::CWindowBase* self, void* /*edx*/);  // framework/win32_synchronize.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);               // framework/folded_getters.cpp

namespace {

using framework::GameAppView;
using framework::PtrSList;
using framework::PtrSListIter;

static_assert(offsetof(GameAppView, active) == 0x1c);
static_assert(offsetof(GameAppView, threads) == 0x24);
static_assert(offsetof(GameAppView, mainWindow) == 0x3c);
static_assert(offsetof(GameAppView, ownsWindow) == 0x40);

// A WCPtrSList link: next, the element.
struct Link {
    Link* next;
    void* element;
};

constexpr std::uintptr_t kApplicationOnStart = 0x005b8d40;  // DirectX::CApplication::OnStart
constexpr std::uintptr_t kApplicationOnExit = 0x005b8fb0;   // DirectX::CApplication::OnExit (jmp [CoUninitialize])
constexpr std::uintptr_t kApplicationSetActive = 0x005b8c30;
constexpr std::uintptr_t kApplicationIsActive = 0x005b8c40;
constexpr std::uintptr_t kThreadSetActive = 0x005b64b0;     // DirectX::CGameThread::SetActive
constexpr std::uintptr_t kGameAppOnStart = 0x005b5510;
constexpr std::uintptr_t kGameAppShutdown = 0x005b5610;
constexpr std::uintptr_t kWindowDestroy = 0x0060fbf0;       // Win32::CWindowBase::Destroy (DestroyWindow)
constexpr std::uintptr_t kListNewLink = 0x00463b50;         // WCPtrListBase::base_new_link
constexpr std::uintptr_t kListInsert = 0x0060b430;          // WCIsvList::insert
constexpr std::uintptr_t kIterAdvance = 0x0060b5f0;         // WCIsvSListIter::operator+=
constexpr std::uintptr_t kErrorHook = 0x0059f200;           // the Watcom containers' (empty) error hook

constexpr std::uint32_t kThreadPartOffset = 0x40;     // the CThread part in a CGameApp
constexpr std::uint32_t kApplicationOffset = 0x1c;    // the thread part minus this: DirectX::CApplication's `this`
constexpr std::uint32_t kDrawExtraOffset = 8;         // CGameAppDraw's thread part is 8 bytes further in
constexpr std::uint32_t kIteratorStart = 1;           // a new iterator's state
constexpr std::uint32_t kSlotStopThreads = 3;
constexpr std::uint32_t kSlotInitialize = 4;
constexpr std::uint32_t kSlotShutdown = 5;
constexpr std::uint32_t kSlotDelete = 0;
constexpr std::uint32_t kSlotGetMainWindow = 6;
constexpr std::uint32_t kSlotGetDrawThread = 7;
constexpr std::uint32_t kWindowSlotCreate = 1;
constexpr std::uint32_t kThreadSlotStartWithWindow = 11;
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (fastcall text, file; line)
constexpr std::uintptr_t kWindowShow = 0x0060fe40;        // Win32::CWindowBase::Show
constexpr std::uintptr_t kWindowHandle = 0x00618250;      // Folded_GetMember4 (the HWND at +4)
constexpr std::uintptr_t kGameAppAddThread = 0x005b56e0;
constexpr std::uintptr_t kGameAppInitialize = 0x005b5550;
constexpr std::int32_t kLineMainWindow = 193;
constexpr std::int32_t kLineDrawThread = 197;
constexpr std::uintptr_t kThreadIterConstruct = 0x005b7d10;  // WCValListIterBase<CGameThread*>(list)
constexpr std::uintptr_t kThreadRequestQuit = 0x005b6490;    // DirectX::CGameThread::RequestQuit
constexpr std::uintptr_t kGetTimeout = 0x005b8c10;           // DirectX::GetTimeout (ECX kind)
constexpr std::uintptr_t kListGet = 0x0060b500;              // WCIsvSListBase::get
constexpr std::uintptr_t kListClearAndDestroy = 0x0060b560;
constexpr std::uint32_t kStopTimeoutKind = 0;     // GetTimeout(0): 25 s (INFINITE with -debug)
constexpr std::uint32_t kSlotWait = 0;            // a thread's slot 0: Wait(timeout, all)
constexpr std::uint32_t kListSlotDestroyLink = 1;
constexpr std::uint8_t kThreadRunning = 4;        // bit 2 of a thread's +0x18
constexpr char kTimeoutPointerName[] = ".PAVCTimeout@Win32@@";

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Arg1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

template <typename Fn>
Fn CallAt(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}

template <typename Fn>
Fn Slot(const void* object, std::uint32_t slot) {
    return reinterpret_cast<Fn>((*static_cast<void* const* const*>(object))[slot]);
}

std::uint8_t* Bytes(void* p) { return static_cast<std::uint8_t*>(p); }
GameAppView* AsApp(void* p) { return static_cast<GameAppView*>(p); }

std::uint32_t IsActive(void* app) {
    return S3RE_CALL_AS(kApplicationIsActive, DirectX_CApplication_IsActive, ThisFn)(app, nullptr);
}
std::uint32_t SetThreadActive(void* thread, std::uint32_t active) {
    return reinterpret_cast<framework::CGameThread*>(thread)->SetActive(active);
}

// The inlined WCPtrSListIter<CGameThread> constructor of the walks.
PtrSListIter ThreadIterator(GameAppView* app) {
    PtrSListIter iterator{};
    iterator.vtable = vtables::kGameThreadListIter;
    // (the compiler's null check of the bag: null only for a null object)
    iterator.list = reinterpret_cast<std::uintptr_t>(app) + 0x20 != 0 ? &app->threads : nullptr;  // noqa-style: offsets
    iterator.current = nullptr;
    iterator.state = kIteratorStart;
    return iterator;
}

std::uint32_t Advance(PtrSListIter* iterator) {
    using Fn = std::uint32_t(__fastcall*)(PtrSListIter* self, void* edx, std::int32_t steps);
    return S3RE_CALL_AS(kIterAdvance, watcom::WCIsvSListIter_Advance, Fn)(iterator, nullptr, 1);
}

// The iterator's current thread (the error hook and null without a list or
// a current link).
void* CurrentThread(PtrSListIter* iterator) {
    if (iterator->list != nullptr && iterator->current != nullptr) {
        return static_cast<Link*>(iterator->current)->element;
    }
    S3RE_CALL_AS(kErrorHook, NoOp, ThisFn)(iterator, nullptr);
    return nullptr;
}

}  // namespace

using ThreadPartFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using AppMemberFn = std::uint32_t(__fastcall*)(s3re::game::framework::GameAppView* self, void* edx);
using AppArgFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

std::uint32_t __fastcall DirectX_CGameApp_OnStart(void* self, void* edx);
std::uint32_t __fastcall DirectX_CGameApp_OnExit(void* self, void* edx);
std::uint32_t __fastcall DirectX_CGameApp_Initialize(s3re::game::framework::GameAppView* self, void* edx);
std::uint32_t __fastcall DirectX_CGameApp_Shutdown(s3re::game::framework::GameAppView* self, void* edx);
std::uint32_t __fastcall DirectX_CGameApp_SetActive(s3re::game::framework::GameAppView* self, void* edx, std::uint32_t active);
std::uint32_t __fastcall DirectX_CGameApp_AddThread(s3re::game::framework::GameAppView* self, void* edx, std::uint32_t thread);
std::uint32_t __fastcall DirectX_CGameAppDraw_OnStart(void* self, void* edx);
std::uint32_t __fastcall DirectX_CGameAppDraw_Shutdown(s3re::game::framework::GameAppView* self, void* edx);
std::uint32_t __fastcall DirectX_CGameAppDraw_Initialize(s3re::game::framework::GameAppView* self, void* edx);
std::uint32_t __fastcall DirectX_CGameApp_StopThreads(s3re::game::framework::GameAppView* self, void* edx);

S3RE_HOOK(0x005b5510, DirectX_CGameApp_OnStart, ThreadPartFn, Original_DirectX_CGameApp_OnStart,
          DirectX_CGameApp_OnStart);
S3RE_HOOK(0x005b5530, DirectX_CGameApp_OnExit, ThreadPartFn, Original_DirectX_CGameApp_OnExit,
          DirectX_CGameApp_OnExit);
S3RE_HOOK(0x005b5550, DirectX_CGameApp_Initialize, decltype(&DirectX_CGameApp_Initialize), Original_DirectX_CGameApp_Initialize,
          DirectX_CGameApp_Initialize);
S3RE_HOOK(0x005b5610, DirectX_CGameApp_Shutdown, AppMemberFn, Original_DirectX_CGameApp_Shutdown,
          DirectX_CGameApp_Shutdown);
S3RE_HOOK(0x005b5620, DirectX_CGameApp_SetActive, decltype(&DirectX_CGameApp_SetActive), Original_DirectX_CGameApp_SetActive,
          DirectX_CGameApp_SetActive);
S3RE_HOOK(0x005b56e0, DirectX_CGameApp_AddThread, decltype(&DirectX_CGameApp_AddThread), Original_DirectX_CGameApp_AddThread,
          DirectX_CGameApp_AddThread);
S3RE_HOOK(0x005b5a30, DirectX_CGameAppDraw_OnStart, ThreadPartFn, Original_DirectX_CGameAppDraw_OnStart,
          DirectX_CGameAppDraw_OnStart);
S3RE_HOOK(0x005b5cb0, DirectX_CGameAppDraw_Shutdown, decltype(&DirectX_CGameAppDraw_Shutdown), Original_DirectX_CGameAppDraw_Shutdown,
          DirectX_CGameAppDraw_Shutdown);
S3RE_HOOK(0x005b5730, DirectX_CGameApp_StopThreads, decltype(&DirectX_CGameApp_StopThreads), Original_DirectX_CGameApp_StopThreads,
          DirectX_CGameApp_StopThreads);
S3RE_HOOK(0x005b5a40, DirectX_CGameAppDraw_Initialize, decltype(&DirectX_CGameAppDraw_Initialize), Original_DirectX_CGameAppDraw_Initialize,
          DirectX_CGameAppDraw_Initialize);

// Purpose: start-up of the game application's own thread (the UI thread):
// the message queue and COM, then the application's Initialize.
std::uint32_t __fastcall DirectX_CGameApp_OnStart(void* self, void* /*edx*/) {
    S3RE_CALL_AS(kApplicationOnStart, DirectX_CApplication_OnStart, ThisFn)(Bytes(self) - kApplicationOffset, nullptr);
    void* const app = Bytes(self) - kThreadPartOffset;
    return Slot<ThisFn>(app, kSlotInitialize)(app, nullptr);
}

// Purpose: end of the game application's thread: the application's
// Shutdown, then COM is released.
std::uint32_t __fastcall DirectX_CGameApp_OnExit(void* self, void* /*edx*/) {
    void* const app = Bytes(self) - kThreadPartOffset;
    Slot<ThisFn>(app, kSlotShutdown)(app, nullptr);
    return S3RE_CALL_AS(kApplicationOnExit, msvc6::ImportThunk_5b8fb0, ThisFn)(Bytes(self) - kApplicationOffset,
                                                                               nullptr);
}

// Purpose: tells every game thread whether the application is active (at
// start-up).
std::uint32_t __fastcall DirectX_CGameApp_Initialize(s3re::game::framework::GameAppView* self, void* /*edx*/) {
    PtrSListIter iterator = ThreadIterator(self);
    std::uint32_t advanced = 0;
    while ((advanced = Advance(&iterator)) != 0) {
        void* const thread = CurrentThread(&iterator);
        SetThreadActive(thread, IsActive(self));
    }
    return advanced;
}

// Purpose: shuts the game application down: stops its threads.
std::uint32_t __fastcall DirectX_CGameApp_Shutdown(s3re::game::framework::GameAppView* self, void* /*edx*/) {
    return Slot<ThisFn>(self, kSlotStopThreads)(self, nullptr);
}

// Purpose: the game was (de)activated (WM_ACTIVATEAPP): every game thread
// and the application's own flag learn it.
std::uint32_t __fastcall DirectX_CGameApp_SetActive(s3re::game::framework::GameAppView* self, void* /*edx*/, std::uint32_t active) {
    PtrSListIter iterator = ThreadIterator(self);
    while (Advance(&iterator) != 0) {
        SetThreadActive(CurrentThread(&iterator), active);
    }
    return S3RE_CALL_AS(kApplicationSetActive, DirectX_CApplication_SetActive, Arg1Fn)(self, nullptr, active);
}

// Purpose: adds a started game thread (logic, drawing, network) to the
// application's list, so that activation and shutdown reach it.
std::uint32_t __fastcall DirectX_CGameApp_AddThread(s3re::game::framework::GameAppView* self, void* /*edx*/, std::uint32_t thread) {
    PtrSList* const list = &self->threads;
    using NewLinkFn = Link*(__fastcall*)(PtrSList* list, void* edx, const std::uint32_t* value);
    Link* const link = S3RE_CALL_AS(kListNewLink, watcom::WCPtrListBase_NewLink, NewLinkFn)(list, nullptr, &thread);
    if (link != nullptr) {
        S3RE_CALL_AS(kListInsert, WCIsvList_Insert, Arg1Fn)(
            list, nullptr, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(link)));
        list->last = link;  // (insert puts it first; the new last link makes it an append)
    } else {
        S3RE_CALL_AS(kErrorHook, NoOp, ThisFn)(list, nullptr);
    }
    return SetThreadActive(reinterpret_cast<void*>(static_cast<std::uintptr_t>(thread)), IsActive(self));
}

// Purpose: start-up of the drawing application's thread: no main window of
// its own yet (Initialize decides); then CGameApp's start-up.
std::uint32_t __fastcall DirectX_CGameAppDraw_OnStart(void* self, void* /*edx*/) {
    std::uint8_t* const gameAppThread = Bytes(self) - kDrawExtraOffset;
    *gameAppThread = 0;  // the object's +0x40 (ownsWindow; Initialize sets it)
    return S3RE_CALL_AS(kGameAppOnStart, DirectX_CGameApp_OnStart, ThisFn)(gameAppThread, nullptr);
}

// Purpose: shuts the drawing application down: stops the threads, then
// destroys and deletes the main window if it is the application's own.
std::uint32_t __fastcall DirectX_CGameAppDraw_Shutdown(s3re::game::framework::GameAppView* self, void* /*edx*/) {
    const std::uint32_t eax = S3RE_CALL_AS(kGameAppShutdown, DirectX_CGameApp_Shutdown, ThisFn)(self, nullptr);
    GameAppView* const app = self;
    if (app->ownsWindow != 0 && app->mainWindow != nullptr) {
        S3RE_CALL_AS(kWindowDestroy, Win32_CWindowBase_Destroy, ThisFn)(app->mainWindow, nullptr);
        if (void* const window = app->mainWindow; window != nullptr) {
            Slot<Arg1Fn>(window, kSlotDelete)(window, nullptr, 1);
        }
        app->mainWindow = nullptr;
        app->ownsWindow = 1;
    }
    return eax;  // not used by the caller
}

// 0x5b57ab..0x5b5822: one thread's wait for its end under the try block;
// true when a CTimeout* was caught (it is returned in `caught`).
int StopThreadsTimeoutFilter(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(record, type_descriptor::kCTimeoutPointer,
                                                             kTimeoutPointerName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

bool WaitForThreadGuarded(PtrSListIter* iterator, void** caught) {
    __try {
        void* const thread = CurrentThread(iterator);
        using TimeoutFn = std::uint32_t(__fastcall*)(std::uint32_t kind);
        const std::uint32_t timeout = S3RE_CALL_AS(kGetTimeout, DirectX_GetTimeout, TimeoutFn)(kStopTimeoutKind);
        using WaitFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t timeout, std::uint32_t all);
        Slot<WaitFn>(thread, kSlotWait)(thread, nullptr, timeout, 1);
        return false;
    } __except (StopThreadsTimeoutFilter(GetExceptionInformation()->ExceptionRecord, caught)) {
        return true;
    }
}

// Purpose: stops every game thread (asks each to quit, waits for each, a
// wait that times out is logged and ignored) and deletes them; used when
// the game window closes and at shutdown.
std::uint32_t __fastcall DirectX_CGameApp_StopThreads(s3re::game::framework::GameAppView* self, void* /*edx*/) {
    GameAppView* const app = self;
    PtrSListIter iterator;
    // (the compiler's null check of the bag: null only for a null object)
    PtrSList* const list = reinterpret_cast<std::uintptr_t>(app) + 0x20 != 0 ? &app->threads : nullptr;  // noqa-style: offsets
    using IterCtorFn = void*(__fastcall*)(PtrSListIter* self, void* edx, PtrSList* list);
    S3RE_CALL_AS(kThreadIterConstruct, watcom::ListIterConstructor_5b7d10, IterCtorFn)(&iterator, nullptr, list);
    iterator.vtable = vtables::kGameThreadValListIter;
    if (g_stoppingThreads != 0) {
        return 0;  // (EAX not used by the callers)
    }
    g_stoppingThreads = 1;
    if (app->threads.count != 0) {
        while (Advance(&iterator) != 0) {
            reinterpret_cast<framework::CGameThread*>(CurrentThread(&iterator))->RequestQuit();
        }
        iterator.current = nullptr;
        iterator.state = kIteratorStart;
        while (Advance(&iterator) != 0) {
            void* caught = nullptr;
            if (WaitForThreadGuarded(&iterator, &caught)) {
                GameDebugLog(texts::kSuppressingTimeout);
                if (caught != nullptr) {
                    msvc6::DeleteCaughtException(caught);
                }
            }
        }
        while (app->threads.last != nullptr) {
            auto* const link = reinterpret_cast<Link*>(static_cast<std::uintptr_t>(
                S3RE_CALL_AS(kListGet, watcom::WCIsvSListBase_Get, Arg1Fn)(&app->threads, nullptr, 0)));
            std::uint8_t* thread = nullptr;  // (a missing link reads +0x18 of null, as the original)
            if (link != nullptr) {
                thread = static_cast<std::uint8_t*>(link->element);
                Slot<Arg1Fn>(&app->threads, kListSlotDestroyLink)(
                    &app->threads, nullptr, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(link)));
            }
            if ((thread[0x18] & kThreadRunning) != 0) {
                GameDebugLog(texts::kLeavingDanglingThread);
            } else if (thread != nullptr) {
                void* const handlePart = thread + 4;
                Slot<Arg1Fn>(handlePart, kSlotDelete)(handlePart, nullptr, 1);
            }
        }
        S3RE_CALL_AS(kListClearAndDestroy, watcom::WCIsvSListBase_ClearAndDestroy, ThisFn)(&app->threads, nullptr);
    }
    g_stoppingThreads = 0;
    return 0;  // (EAX not used by the callers)
}

// Purpose: start-up of the drawing application: gets (and if it is its
// own, creates) the main window, shows it, starts the draw thread on it,
// and adds the thread to the application's threads.
std::uint32_t __fastcall DirectX_CGameAppDraw_Initialize(s3re::game::framework::GameAppView* self, void* /*edx*/) {
    GameAppView* const app = self;
    using ThrowFn = void(__fastcall*)(const char* text, const char* file, std::int32_t line);
    if (app->mainWindow == nullptr) {
        const auto owns = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&app->ownsWindow));
        app->mainWindow =
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(Slot<Arg1Fn>(self, kSlotGetMainWindow)(self, nullptr, owns)));
        if (app->mainWindow == nullptr) {
            S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, ThrowFn)(
                texts::kLpMainWindow.c_str(), texts::kGamebaseFile.c_str(), kLineMainWindow);
        }
    }
    void* const drawThread =
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Slot<ThisFn>(self, kSlotGetDrawThread)(self, nullptr)));
    if (drawThread == nullptr) {
        S3RE_CALL_AS(kThrowOutOfMemory, Win32_ThrowOutOfMemory, ThrowFn)(texts::kLpDrawThread.c_str(),
                                                                         texts::kGamebaseFile.c_str(), kLineDrawThread);
    }
    if (app->ownsWindow != 0) {
        const std::uint8_t allocator = 0;  // the original's are uninitialized stack bytes (all freed)
        msvc6::String title;
        framework::MakeEmpty(&title, allocator);
        framework::AssignThroughAssigns(&title, texts::kGameWindowTitle.c_str(), allocator);
        void* const window = app->mainWindow;
        Slot<Arg1Fn>(window, kWindowSlotCreate)(window, nullptr,
                                                static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&title)));
        msvc6::String_Split(&title, nullptr);
        framework::EraseAndFree(&title);
    }
    S3RE_CALL_AS(kWindowShow, Win32_CWindowBase_Show, ThisFn)(app->mainWindow, nullptr);
    const std::uint32_t handle = S3RE_CALL_AS(kWindowHandle, Folded_GetMember4, ThisFn)(app->mainWindow, nullptr);
    Slot<Arg1Fn>(drawThread, kThreadSlotStartWithWindow)(drawThread, nullptr, handle);
    S3RE_CALL_AS(kGameAppAddThread, DirectX_CGameApp_AddThread, Arg1Fn)(
        self, nullptr, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(drawThread)));
    return S3RE_CALL_AS(kGameAppInitialize, DirectX_CGameApp_Initialize, ThisFn)(self, nullptr);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// An arena (passed to CalleeStubs as the "world", so ECX and pointer
// arguments are recorded as arena offsets) holds the application object
// with a fake vtable whose slots log their calls, a thread list of 0..5
// links (sometimes a broken one: no list, a link without element), the
// threads and the main window (fake vtable too). Stubbed callees (recorded
// with their arguments): CGameThread::SetActive, CApplication::OnStart /
// OnExit, base_new_link (hands out the next free link in the arena, or
// null), CWindowBase::Destroy and the error hook. The list walk itself
// (0x60b5f0), WCIsvList::insert, IsActive and CApplication::SetActive run
// for real. Compared: EAX (where used), the logs and the arena bytes.

namespace {

constexpr std::size_t kArenaBytes = 0x400;
constexpr std::uint32_t kAppAt = 0x40;      // the application object in the arena
constexpr std::uint32_t kLinksAt = 0x100;   // up to 8 links
constexpr std::uint32_t kThreadsAt = 0x200; // the threads (0x10 bytes each)
constexpr std::uint32_t kWindowAt = 0x300;
constexpr std::uint32_t kNewLinkAt = 0x380;  // the link base_new_link hands out

std::vector<std::uint32_t>* g_log = nullptr;
std::uint8_t* g_arena = nullptr;

std::uint32_t Offset(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p) - reinterpret_cast<std::uintptr_t>(g_arena));
}

template <std::uint32_t N>
std::uint32_t __fastcall FakeSlot0(void* self, void*) {
    g_log->insert(g_log->end(), {0x100 + N, Offset(self)});
    return 0x5100 + N;
}
template <std::uint32_t N>
std::uint32_t __fastcall FakeSlot1(void* self, void*, std::uint32_t a) {
    g_log->insert(g_log->end(), {0x100 + N, Offset(self), a});
    return 0x5200 + N;
}

void* const kFakeAppVtable[] = {nullptr, nullptr, reinterpret_cast<void*>(&FakeSlot1<2>),
                                reinterpret_cast<void*>(&FakeSlot0<3>), reinterpret_cast<void*>(&FakeSlot0<4>),
                                reinterpret_cast<void*>(&FakeSlot0<5>)};
void* const kFakeWindowVtable[] = {reinterpret_cast<void*>(&FakeSlot1<0x10>)};

using Functions = struct {
    ThreadPartFn onStart, onExit, drawOnStart;
    AppMemberFn initialize, shutdown, drawShutdown;
    AppArgFn setActive, addThread;
};

Functions Originals() {
    return {Original_DirectX_CGameApp_OnStart,    Original_DirectX_CGameApp_OnExit,
            Original_DirectX_CGameAppDraw_OnStart, test::AnyFunction(Original_DirectX_CGameApp_Initialize),
            Original_DirectX_CGameApp_Shutdown,   test::AnyFunction(Original_DirectX_CGameAppDraw_Shutdown),
            test::AnyFunction(Original_DirectX_CGameApp_SetActive),  test::AnyFunction(Original_DirectX_CGameApp_AddThread)};
}

Functions Ours() {
    return {&DirectX_CGameApp_OnStart,   &DirectX_CGameApp_OnExit,   &DirectX_CGameAppDraw_OnStart,
            test::AnyFunction(&DirectX_CGameApp_Initialize), &DirectX_CGameApp_Shutdown, test::AnyFunction(&DirectX_CGameAppDraw_Shutdown),
            test::AnyFunction(&DirectX_CGameApp_SetActive), test::AnyFunction(&DirectX_CGameApp_AddThread)};
}

struct Outcome {
    std::uint32_t eax = 0;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    std::uint8_t arena[kArenaBytes];
};

struct CaseInput {
    std::uint32_t op;
    alignas(4) std::uint8_t arena[kArenaBytes];
    std::uint32_t arg;
    bool newLinkFails;
};

// Both runs use this arena (the same addresses), so pointers compare as they are.
alignas(16) std::uint8_t g_testArena[kArenaBytes];

Outcome RunCase(const Functions& f, const CaseInput& in) {
    Outcome out;
    std::uint8_t* const arena = g_testArena;
    std::memcpy(arena, in.arena, kArenaBytes);
    const auto base = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(arena));
    *reinterpret_cast<void* const**>(arena + kAppAt) = kFakeAppVtable;
    *reinterpret_cast<void* const**>(arena + kWindowAt) = kFakeWindowVtable;
    g_log = &out.log;
    g_arena = arena;
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(arena));
        stubs.Install<1, kThreadSetActive>([](CGameData*, std::uint32_t self, const std::uint32_t*) {
            return 0x7700u + self;
        });
        stubs.Install<0, kApplicationOnStart>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x7801u; });
        stubs.Install<0, kApplicationOnExit>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x7802u; });
        stubs.Install<0, kWindowDestroy>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x7803u; });
        stubs.Install<0, kErrorHook>();
        const bool fails = in.newLinkFails;
        stubs.Install<1, kListNewLink>([fails](CGameData* world, std::uint32_t, const std::uint32_t* args) {
            if (fails) {
                return 0u;
            }
            auto* const link = reinterpret_cast<Link*>(reinterpret_cast<std::uintptr_t>(world) + kNewLinkAt);
            link->next = nullptr;
            link->element = reinterpret_cast<void*>(static_cast<std::uintptr_t>(
                *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(args[0]))));
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(link));
        });
        void* const app = arena + kAppAt;
        switch (in.op) {
            case 0: out.eax = f.onStart(arena + kAppAt + kThreadPartOffset, nullptr); break;
            case 1: out.eax = f.onExit(arena + kAppAt + kThreadPartOffset, nullptr); break;
            case 2: out.eax = f.drawOnStart(arena + kAppAt + kThreadPartOffset + kDrawExtraOffset, nullptr); break;
            case 3: out.eax = f.initialize(static_cast<s3re::game::framework::GameAppView*>(app), nullptr); break;
            case 4: out.eax = f.shutdown(static_cast<s3re::game::framework::GameAppView*>(app), nullptr); break;
            case 5: f.drawShutdown(static_cast<s3re::game::framework::GameAppView*>(app), nullptr); break;
            case 6: out.eax = f.setActive(app, nullptr, in.arg); break;
            default: out.eax = f.addThread(app, nullptr, base + kThreadsAt + (in.arg & 0x30)); break;
        }
        out.calls = stubs.Take();
    }
    g_log = nullptr;
    std::memcpy(out.arena, arena, kArenaBytes);
    return out;
}

void RandomInput(test::Rng& rng, CaseInput& in) {
    in.op = rng.Below(8);
    rng.Fill(in.arena, sizeof(in.arena));
    in.arg = rng.Chance(1, 3) ? rng.Below(2) : rng.Next32();
    in.newLinkFails = rng.Chance(1, 5);
    auto put = [&](std::uint32_t at, std::uint32_t value) { std::memcpy(in.arena + at, &value, 4); };
    auto pointer = [](std::uint32_t at) {
        return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_testArena)) + at;
    };
    // The thread list: `count` links in a ring, the last at +0x2c.
    const std::uint32_t count = rng.Below(6);
    const std::uint32_t list = kAppAt + 0x24;
    put(list + 0x08, count == 0 ? 0 : pointer(kLinksAt + 8 * (count - 1)));
    put(list + 0x0c, count);
    for (std::uint32_t i = 0; i < count; ++i) {
        put(kLinksAt + 8 * i, pointer(kLinksAt + 8 * ((i + 1) % count)));
        const bool noElement = rng.Chance(1, 16);
        put(kLinksAt + 8 * i + 4, noElement ? 0 : pointer(kThreadsAt + 0x10 * i));
    }
    in.arena[kAppAt + 0x1c] = rng.Chance(1, 2) ? static_cast<std::uint8_t>(rng.Below(2)) : in.arena[kAppAt + 0x1c];
    // The main window: ours or not, present or not.
    put(kAppAt + 0x3c, rng.Chance(1, 4) ? 0 : pointer(kWindowAt));
    in.arena[kAppAt + 0x40] = rng.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(rng.Next32());
}

bool CompareOnce(test::Context& ctx, const Functions& ours, int index) {
    CaseInput in;
    RandomInput(ctx.rng(), in);
    const Outcome a = RunCase(Originals(), in);
    const Outcome b = RunCase(ours, in);
    bool same = true;
    if (in.op != 5) {
        same &= S3RE_EXPECT_EQ(a.eax, b.eax);
    }
    same &= S3RE_EXPECT(a.log == b.log);
    same &= S3RE_EXPECT(a.calls == b.calls);
    same &= S3RE_EXPECT_MEM_EQ(a.arena, b.arena, kArenaBytes);
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "  case %d, op %u", index, in.op);
    }
    return same;
}

void Compare(test::Context& ctx, const Functions& ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        if (!CompareOnce(ctx, ours, i)) {
            return;
        }
    }
}

std::uint32_t __fastcall WrongSetActive(void* self, void* /*edx*/, std::uint32_t active) {
    return CallAt<Arg1Fn>(kApplicationSetActive)(self, nullptr, active);  // wrong: the threads are not told
}

std::uint32_t __fastcall WrongAddThread(s3re::game::framework::GameAppView* self, void* edx, std::uint32_t thread) {
    const std::uint32_t r = DirectX_CGameApp_AddThread(self, edx, thread);
    AsApp(self)->threads.last = nullptr;  // wrong: the last link is not the new one
    return r;
}

}  // namespace

S3RE_TEST(DirectXGameApp_MatchOriginal) {
    Compare(ctx, Ours(), 20000);
}

S3RE_TEST(DirectXGameApp_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Functions wrong = Ours();
        wrong.setActive = &WrongSetActive;
        Compare(probe, wrong, 2000);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Functions wrong = Ours();
        wrong.addThread = test::AnyFunction(&WrongAddThread);
        Compare(probe, wrong, 2000);
        S3RE_EXPECT(probe.failures() > 0);
    }
}

// CGameAppDraw::Initialize: the application (arena) with fake slots 6 / 7,
// the window (fake slot 1, Create: the title recorded by contents) and the
// draw thread (fake slot 11); Show, the HWND getter, AddThread and
// CGameApp::Initialize are stubs. Both slots always return objects (a null
// one ends in ThrowOutOfMemory: the emulator spec covers that).
namespace {

std::uint8_t g_ownsAfter = 0;

std::uint32_t __fastcall FakeCreate(void* self, void*, std::uint32_t title) {
    const auto* s = reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(title));
    std::uint32_t h = 2166136261u;
    for (std::uint32_t k = 0; s->ptr != nullptr && k < s->len; ++k) {
        h = (h ^ static_cast<std::uint8_t>(s->ptr[k])) * 16777619u;
    }
    g_log->insert(g_log->end(), {0x201, Offset(self), s->len, h});
    return 0x6201;
}
std::uint32_t __fastcall FakeGetMainWindow(void* self, void*, std::uint32_t owns) {
    auto* const flag = reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(owns));
    g_log->insert(g_log->end(), {0x106, Offset(self), Offset(flag)});
    *flag = g_ownsAfter;
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_arena + kWindowAt));
}
std::uint32_t __fastcall FakeGetDrawThread(void* self, void*) {
    g_log->insert(g_log->end(), {0x107, Offset(self)});
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_arena + kThreadsAt));
}
std::uint32_t __fastcall FakeStartWithWindow(void* self, void*, std::uint32_t window) {
    g_log->insert(g_log->end(), {0x10b, Offset(self), window});
    return 0x610b;
}
void* const kInitAppVtable[] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
                                reinterpret_cast<void*>(&FakeGetMainWindow),
                                reinterpret_cast<void*>(&FakeGetDrawThread)};
void* const kInitWindowVtable[] = {nullptr, reinterpret_cast<void*>(&FakeCreate)};
void* const kInitThreadVtable[] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
                                   nullptr, nullptr, nullptr, nullptr, nullptr,
                                   reinterpret_cast<void*>(&FakeStartWithWindow)};

bool CompareInitializeOnce(test::Context& ctx, AppMemberFn ours, int index) {
    test::Rng& rng = ctx.rng();
    alignas(4) std::uint8_t input[kArenaBytes];
    rng.Fill(input, sizeof(input));
    const bool hasWindow = rng.Chance(1, 2);
    g_ownsAfter = rng.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(1 + rng.Below(255));
    Outcome out[2];
    for (int run = 0; run < 2; ++run) {
        std::memcpy(g_testArena, input, kArenaBytes);
        g_arena = g_testArena;
        *reinterpret_cast<void* const**>(g_arena + kAppAt) = kInitAppVtable;
        *reinterpret_cast<void* const**>(g_arena + kWindowAt) = kInitWindowVtable;
        *reinterpret_cast<void* const**>(g_arena + kThreadsAt) = kInitThreadVtable;
        *reinterpret_cast<void**>(g_arena + kAppAt + 0x3c) = hasWindow ? g_arena + kWindowAt : nullptr;
        g_log = &out[run].log;
        {
            test::CalleeStubs stubs;
            stubs.SetWorld(reinterpret_cast<CGameData*>(g_arena));
            stubs.Install<0, kWindowShow>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x7a01u; });
            stubs.Install<0, kWindowHandle>([](CGameData*, std::uint32_t self, const std::uint32_t*) {
                return 0x7b00u + self;
            });
            stubs.Install<1, kGameAppAddThread>([](CGameData*, std::uint32_t, const std::uint32_t*) {
                return 0x7c01u;
            });
            stubs.Install<0, kGameAppInitialize>([](CGameData*, std::uint32_t, const std::uint32_t*) {
                return 0x7d01u;
            });
            out[run].eax = (run == 0 ? static_cast<AppMemberFn>(test::AnyFunction(Original_DirectX_CGameAppDraw_Initialize)) : ours)(reinterpret_cast<s3re::game::framework::GameAppView*>(g_arena + kAppAt), nullptr);
            out[run].calls = stubs.Take();
        }
        g_log = nullptr;
        std::memcpy(out[run].arena, g_arena, kArenaBytes);
    }
    bool same = S3RE_EXPECT_EQ(out[0].eax, out[1].eax);
    same &= S3RE_EXPECT(out[0].log == out[1].log);
    same &= S3RE_EXPECT(out[0].calls == out[1].calls);
    same &= S3RE_EXPECT_MEM_EQ(out[0].arena, out[1].arena, kArenaBytes);
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "  initialize case %d, window %d, owns %u", index, hasWindow ? 1 : 0,
                 g_ownsAfter);
    }
    return same;
}

void CompareInitialize(test::Context& ctx, AppMemberFn ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        if (!CompareInitializeOnce(ctx, ours, i)) {
            return;
        }
    }
}

std::uint32_t __fastcall WrongDrawInitialize(s3re::game::framework::GameAppView* self, void* edx) {
    AsApp(self)->ownsWindow = 0;  // wrong: the window is never created
    return DirectX_CGameAppDraw_Initialize(self, edx);
}

}  // namespace

S3RE_TEST(DirectXGameAppDrawInitialize_MatchOriginal) {
    CompareInitialize(ctx, test::AnyFunction(&DirectX_CGameAppDraw_Initialize), 5000);
}

S3RE_TEST(DirectXGameAppDrawInitialize_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareInitialize(probe, test::AnyFunction(&WrongDrawInitialize), 500);
    S3RE_EXPECT(probe.failures() > 0);
}

// CGameApp::StopThreads: the application in the arena with 0..5 threads in
// its list (the list's own vtable a fake whose slot 1 logs the freed link);
// each thread's slot 0 (Wait) logs and sometimes throws a real
// Win32::CTimeout (Win32::ThrowTimeout 0x610ba0), which both catch and
// delete; its CWin32Handle part (+4) has a logging deleting destructor and
// +0x18 a random "running" bit. RequestQuit, GetTimeout, get (it unlinks
// the first link), clearAndDestroy are stubs; the list walk is real.
// Compared: the logs, the calls, the arena and the re-entry flag.
namespace {

test::Rng* g_throwRng = nullptr;

std::uint32_t __fastcall FakeWait(void* self, void*, std::uint32_t timeout, std::uint32_t all) {
    g_log->insert(g_log->end(), {0x300, Offset(self), timeout, all});
    if (g_throwRng != nullptr && g_throwRng->Chance(1, 3)) {
        S3RE_CALL(0x00610ba0, Win32_ThrowTimeout)("wait", "test", 7);
    }
    return 0x6300;
}
std::uint32_t __fastcall FakeDeleteThread(void* self, void*, std::uint32_t flags) {
    g_log->insert(g_log->end(), {0x301, Offset(self), flags});
    return 0x6301;
}
std::uint32_t __fastcall FakeListDestroyLink(void* self, void*, std::uint32_t link) {
    g_log->insert(g_log->end(), {0x302, Offset(self), Offset(reinterpret_cast<void*>(static_cast<std::uintptr_t>(link)))});
    return 0x6302;
}
void* const kStopThreadVtable[] = {reinterpret_cast<void*>(&FakeWait)};
void* const kStopHandleVtable[] = {reinterpret_cast<void*>(&FakeDeleteThread)};
void* const kStopListVtable[] = {nullptr, reinterpret_cast<void*>(&FakeListDestroyLink)};

bool CompareStopOnce(test::Context& ctx, AppMemberFn ours, int index) {
    test::Rng& rng = ctx.rng();
    alignas(4) std::uint8_t input[kArenaBytes];
    rng.Fill(input, sizeof(input));
    const auto base = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_testArena));
    auto put = [&](std::uint32_t at, std::uint32_t value) { std::memcpy(input + at, &value, 4); };
    const std::uint32_t count = rng.Below(6);
    const std::uint32_t list = kAppAt + 0x24;
    put(list, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(kStopListVtable)));
    put(list + 0x08, count == 0 ? 0 : base + kLinksAt + 8 * (count - 1));
    put(list + 0x0c, rng.Chance(1, 8) ? 0 : count);
    for (std::uint32_t i = 0; i < count; ++i) {
        put(kLinksAt + 8 * i, base + kLinksAt + 8 * ((i + 1) % count));
        put(kLinksAt + 8 * i + 4, base + kThreadsAt + 0x20 * i);
        put(kThreadsAt + 0x20 * i, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(kStopThreadVtable)));
        put(kThreadsAt + 0x20 * i + 4, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(kStopHandleVtable)));
    }
    const std::uint8_t stopping = rng.Chance(1, 8) ? 1 : 0;
    const std::uint64_t throwSeed = rng.Next64();
    Outcome out[2];
    std::uint8_t stoppingAfter[2];
    const std::uint8_t savedStopping = g_stoppingThreads;
    for (int run = 0; run < 2; ++run) {
        std::memcpy(g_testArena, input, kArenaBytes);
        g_arena = g_testArena;
        g_stoppingThreads = stopping;
        test::Rng throwRng(throwSeed);
        g_throwRng = &throwRng;
        g_log = &out[run].log;
        {
            test::CalleeStubs stubs;
            stubs.SetWorld(reinterpret_cast<CGameData*>(g_arena));
            stubs.Install<0, kThreadRequestQuit>();
            stubs.Install<0, kGetTimeout>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 25000u; });
            stubs.Install<0, kListClearAndDestroy>();
            stubs.Install<1, kListGet>([](CGameData* world, std::uint32_t self, const std::uint32_t*) {
                auto* const at = reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uintptr_t>(world) + self);
                Link* last = nullptr;
                std::memcpy(&last, at + 8, 4);
                if (last == nullptr) {
                    return 0u;
                }
                Link* const first = last->next;
                if (first == last) {
                    std::memset(at + 8, 0, 4);
                } else {
                    last->next = first->next;
                }
                return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(first));
            });
            (run == 0 ? static_cast<AppMemberFn>(test::AnyFunction(Original_DirectX_CGameApp_StopThreads)) : ours)(reinterpret_cast<s3re::game::framework::GameAppView*>(g_arena + kAppAt), nullptr);
            out[run].calls = stubs.Take();
        }
        g_throwRng = nullptr;
        g_log = nullptr;
        stoppingAfter[run] = g_stoppingThreads;
        std::memcpy(out[run].arena, g_arena, kArenaBytes);
    }
    g_stoppingThreads = savedStopping;
    bool same = S3RE_EXPECT(out[0].log == out[1].log);
    same &= S3RE_EXPECT(out[0].calls == out[1].calls);
    same &= S3RE_EXPECT_MEM_EQ(out[0].arena, out[1].arena, kArenaBytes);
    same &= S3RE_EXPECT_EQ(stoppingAfter[0], stoppingAfter[1]);
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "  stop case %d, threads %u, stopping %u", index, count, stopping);
    }
    return same;
}

void CompareStop(test::Context& ctx, AppMemberFn ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        if (!CompareStopOnce(ctx, ours, i)) {
            return;
        }
    }
}

std::uint32_t __fastcall WrongStopThreads(s3re::game::framework::GameAppView* self, void* edx) {
    g_stoppingThreads = 0;  // wrong: no re-entry guard
    return DirectX_CGameApp_StopThreads(self, edx);
}

}  // namespace

S3RE_TEST(DirectXGameAppStopThreads_MatchOriginal) {
    CompareStop(ctx, test::AnyFunction(&DirectX_CGameApp_StopThreads), 5000);
}

S3RE_TEST(DirectXGameAppStopThreads_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareStop(probe, test::AnyFunction(&WrongStopThreads), 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

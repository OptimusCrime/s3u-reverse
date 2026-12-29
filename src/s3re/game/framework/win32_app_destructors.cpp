// Destructors of the application and messaged-thread classes
// (Win32\Classes.cpp, DirectX\Gamebase.cpp; RTTI names), which have the
// thread class Win32::CThread and Win32::CMessageQueue as virtual bases.
//
// Each destructor first stores the class's vtables: the primary one at the
// object's start (not for CMessagedThread, whose start is its vbptr), the
// CThread part's two (its own and its CWin32Handle part's, 4 bytes later)
// and the CMessageQueue part's, at the offsets the object's virtual-base
// table gives (entry 1: the CThread part, entry 2: the CMessageQueue part,
// relative to the vbptr), and then the vtordisp dwords just before the
// virtual bases (the offset minus the class's fixed distance). The table
// is re-read for every store, as the original does.
//
// DirectX::CGameApp::~CGameApp (0x005b53d0; ECX = the object + 0x44, its
//   CThread part's CWin32Handle): vbptr at +4; vtables 0x65c8c0 / 0x65c898 /
//   0x65c88c / 0x65c87c, vtordisps entry - 0x3c / entry - 0x68; then the
//   thread bag at +0x20 is destroyed as ~CWin32WaitableBag (inlined, below),
//   then ~CWindowedApp (0x60f7c0) with the object + 0x24. EAX: its.
// Win32::CWin32WaitableBag<DirectX::CGameThread>::~CWin32WaitableBag
//   (0x005b8460): vtable 0x65c8ec, the list at +4 gets vtable 0x65c8dc; while
//   the list has a last link: get(0) (0x60b500) takes the first link, the
//   list's slot 1 (base_destroy_link) frees it and the thread it held is
//   deleted (its CWin32Handle part's slot 0 with 1); then clearAndDestroy
//   (0x60b560); the list (null if the bag were null) as WCValListBase
//   (0x65c928: with a last link the error hook 0x59f200 and clearAndDestroy
//   again) and WCIsvSListBase (0x65c91c, its destructor 0x60b5a0); then
//   ~CObject (0x610330) on the bag. EAX: 0x60b5a0's (~CObject keeps it).
// Win32::CWin32WaitableBag<Win32::CWin32Waitable>::~CWin32WaitableBag
//   (0x00463020; Dirk\MenuNetThread.cpp's instance, wip/net-r15): the same
//   code with the vtables 0x65733c / 0x65732c / 0x657430 / 0x657424 (the
//   list's slot 1 is the same base_destroy_link 0x5b7ff0).
// DirectX::CGameAppDraw::~CGameAppDraw (0x005b59d0; ECX = the object +
//   0x4c): vtables 0x65c98c / 0x65c964 / 0x65c958 / 0x65c948, vtordisps
//   entry - 0x44 / entry - 0x70, then ~CGameApp with the object + 0x44 (a
//   jmp).
// Win32::CMessagedThread::~CMessagedThread (0x0060f340; ECX = the object +
//   0x10): vbptr at +0; vtables 0x65d7b8 / 0x65d7ac / 0x65d79c, vtordisp
//   entry - 0xc; then the started event (+4), if any, is deleted (its +4
//   part's slot 0 with 1). EAX: that call's, else the table's entry 1.
// Win32::CWindowedApp::~CWindowedApp (0x0060f7c0; ECX = the object +
//   0x24): vbptr at +4; vtables 0x65d830 / 0x65d808 / 0x65d7fc / 0x65d7ec,
//   vtordisps entry - 0x1c / entry - 0x48; then ~CMessagedThread on its base
//   at +0xc (ECX = +0x1c), then ~CApplication (0x60ed50) on +0x14. EAX:
//   ~CApplication's.
// WCValListBase<CGameThread*>::base_destroy_link (0x005b7ff0, the thread
//   list's slot 1): (link) ret 4: with a link: the element's destructor (a
//   no-op folded into DebugLog 0x428720, ECX = the link), then the list's
//   deallocator (+0x14; __fastcall link, 8) or operator delete. EAX: theirs
//   (without a link the caller's; the callers ignore it).
// Scalar deleting destructors of the virtual-base classes ((flags) ret 4;
//   ECX = the CThread part's CWin32Handle, the object = ECX - K): the class's
//   destructor (ECX), the CMessageQueue part's ~CObject (through the jmp
//   thunk 0x5befd0, at the object + Q), ~CThread (0x60dff0, ECX), then
//   operator delete(object) if flags bit 0. EAX = the object.
//     0x005b8760 DirectX::CGameApp      K 0x44  ~CGameApp 0x5b53d0      Q 0x6c
//     0x005b8830 DirectX::CGameAppDraw  K 0x4c  ~CGameAppDraw 0x5b59d0  Q 0x74
//     0x005b9100 DirectX::CApplication  K 0x28  0x5b53c0               Q 0x50
//     0x00610210 Win32::CMessagedThread K 0x10  ~CMessagedThread 0x60f340 Q 0x34
//     0x006102b0 Win32::CWindowedApp    K 0x24  ~CWindowedApp 0x60f7c0  Q 0x4c
//     0x006101a0 Win32::CApplication    K 0x14  ~CApplication 0x60ed50  (none)
//   (0x6101a0 is a function start inside Ghidra's 0x610190, whose vtordisp
//   thunk jumps to it.)

#include "watcom/isv_slist.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "msvc6/virtual_class.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct SLink;
struct IsvSList;
SLink* __fastcall WCIsvSListBase_Get(IsvSList* self, void* /*edx*/, std::int32_t index);  // ../watcom/isv_slist.cpp
}  // namespace s3re::watcom

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __cdecl AdjustorThunk_5b53c0();  // ../msvc6/thunks_adjustor.cpp
void __cdecl HostCrt_Free(void* block);                  // ../msvc6/host_crt_heap.cpp (the host's free, a naked function)
}  // namespace s3re::msvc6

namespace s3re::game {

using framework::CApplication;
using framework::CDirectXApplication;
using framework::CGameApp;
using framework::CGameAppDraw;
using framework::CMessagedThread;
using framework::CWindowedApp;
using framework::ThreadThis;

// Our replacements called here (S3RE_CALL, game/call.h).
void NoOp();                                                                // ai/ai_constant_slots.cpp
void __fastcall WCIsvListBase_Destroy(s3re::watcom::IsvSList* self, void* /*edx*/);  // framework/framework_small.cpp
void __fastcall Win32_CObject_Destroy(s3re::game::framework::CObject* self, void* /*edx*/);           // framework/win32_classes.cpp
void __fastcall Win32_CThread_Destroy(s3re::game::framework::CWin32Handle* self, void*);          // framework/win32_thread_destructors.cpp
void __fastcall Win32_CApplication_Destroy(s3re::game::framework::ThreadThis<s3re::game::framework::CApplication>* self, void* /*edx*/);  // framework/win32_app_members.cpp

void __fastcall DirectX_CGameApp_Destructor(s3re::game::framework::ThreadThis<s3re::game::framework::CGameApp>* self, void* edx);
void __fastcall Win32_CWin32WaitableBag_CGameThread_Destructor(s3re::game::framework::CWin32WaitableBag<s3re::game::framework::CGameThread>* self, void* edx);
void __fastcall Win32_CWin32WaitableBag_Waitable_Destructor(s3re::game::framework::CWin32WaitableBag<s3re::game::framework::CWin32Waitable>* self, void* edx);
void __fastcall DirectX_CGameAppDraw_Destructor(s3re::game::framework::ThreadThis<s3re::game::framework::CGameAppDraw>* self, void* edx);
void __fastcall Win32_CMessagedThread_Destructor(s3re::game::framework::ThreadThis<s3re::game::framework::CMessagedThread>* self, void* edx);
void __fastcall Win32_CWindowedApp_Destructor(s3re::game::framework::ThreadThis<s3re::game::framework::CWindowedApp>* self, void* edx);
std::uint32_t __fastcall WCValListBase_CGameThread_DestroyLink(s3re::watcom::IsvSList* self, void* edx, s3re::watcom::SLink* link);
s3re::game::framework::CGameApp* __fastcall DirectX_CGameApp_DeletingDestructor(s3re::game::framework::ThreadThis<s3re::game::framework::CGameApp>* self, void* edx, std::uint32_t flags);
s3re::game::framework::CGameAppDraw* __fastcall DirectX_CGameAppDraw_DeletingDestructor(s3re::game::framework::ThreadThis<s3re::game::framework::CGameAppDraw>* self, void* edx,
                                                                 std::uint32_t flags);
s3re::game::framework::CDirectXApplication* __fastcall DirectX_CApplication_DeletingDestructor(s3re::game::framework::ThreadThis<s3re::game::framework::CDirectXApplication>* self,
                                                                        void* edx, std::uint32_t flags);
s3re::game::framework::CMessagedThread* __fastcall Win32_CMessagedThread_DeletingDestructor(s3re::game::framework::ThreadThis<s3re::game::framework::CMessagedThread>* self, void* edx,
                                                                     std::uint32_t flags);
s3re::game::framework::CWindowedApp* __fastcall Win32_CWindowedApp_DeletingDestructor(s3re::game::framework::ThreadThis<s3re::game::framework::CWindowedApp>* self, void* edx,
                                                               std::uint32_t flags);
s3re::game::framework::CApplication* __fastcall Win32_CApplication_DeletingDestructor(s3re::game::framework::ThreadThis<s3re::game::framework::CApplication>* self, void* edx,
                                                               std::uint32_t flags);

namespace {

constexpr std::uintptr_t kObjectDestroyThunk = 0x005befd0;  // jmp ~CObject (the CMessageQueue part)
constexpr std::uintptr_t kThreadDestroy = 0x0060dff0;       // Win32::CThread::~CThread
S3RE_CODE_CONSTANT std::uintptr_t kGameAppDestroy = S3RE_CODE(0x005b53d0, DirectX_CGameApp_Destructor);
S3RE_CODE_CONSTANT std::uintptr_t kGameAppDrawDestroy = S3RE_CODE(0x005b59d0, DirectX_CGameAppDraw_Destructor);
S3RE_CODE_CONSTANT std::uintptr_t kDirectXApplicationDestroy = S3RE_CODE(0x005b53c0, AdjustorThunk_5b53c0);  // add ecx,-4; jmp ~CWindowedApp
S3RE_CODE_CONSTANT std::uintptr_t kMessagedThreadDestroy = S3RE_CODE(0x0060f340, Win32_CMessagedThread_Destructor);
S3RE_CODE_CONSTANT std::uintptr_t kWindowedAppDestroy = S3RE_CODE(0x0060f7c0, Win32_CWindowedApp_Destructor);
S3RE_CODE_CONSTANT std::uintptr_t kApplicationDestroy = S3RE_CODE(0x0060ed50, Win32_CApplication_Destroy);  // Win32::CApplication::~CApplication
constexpr std::uintptr_t kListGet = 0x0060b500;             // WCIsvSListBase::get
constexpr std::uintptr_t kListClearAndDestroy = 0x0060b560;
constexpr std::uintptr_t kListBaseDestroy = 0x0060b5a0;     // ~WCIsvListBase
constexpr std::uintptr_t kErrorHook = 0x0059f200;
constexpr std::uintptr_t kElementDestroy = 0x00428720;      // the element's (empty) destructor, folded into DebugLog
constexpr std::uint32_t kDeleteFlag = 1;  // the deleting destructors' "free the memory too"

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using framework::CMessageQueue;
using framework::CThread;
using framework::CWin32Handle;

// A WCPtrSList link.
using Link = watcom::SLink;

// The rest of a deleting destructor after the class's destructor: the
// CMessageQueue part's ~CObject (if the class has one), ~CThread, then the
// memory if `flags` bit 0. EAX = the object.
template <typename Object>
Object* DestroyVirtualBases(ThreadThis<Object>* self, std::uint32_t flags, bool withQueue) {
    Object* const object = framework::ObjectFromThread(self);
    if (withQueue) {
        S3RE_CALL(kObjectDestroyThunk, Win32_CObject_Destroy)(framework::QueueOverridePlace(object), nullptr);
    }
    S3RE_CALL(kThreadDestroy, Win32_CThread_Destroy)(self, nullptr);
    if ((flags & kDeleteFlag) != 0) {
        msvc6::GameOperatorDelete(object);
    }
    return object;
}

constexpr bool kWithQueue = true;

}  // namespace

// ---------------------------------------------------------------------------
// The destructors (of the class's own part: the virtual bases are destroyed
// by whoever destroys the whole object)
// ---------------------------------------------------------------------------

namespace framework {

CMessagedThread::~CMessagedThread() noexcept(false) {
    S3RE_PART_FUNCTION(MessagedThread_DestroyPart, 4);
    S3RE_ORIGINAL_VTABLE(static_cast<CThread*>(this), kCMessagedThread_thread);
    S3RE_ORIGINAL_VTABLE(static_cast<CWin32Handle*>(this), kCMessagedThread_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCMessagedThread_queue);
    delete startedEvent;
}

CWindowedApp::~CWindowedApp() noexcept(false) {
    S3RE_PART_FUNCTION(WindowedApp_DestroyPart, 4);
    S3RE_ORIGINAL_VTABLE(this, kCWindowedApp);
    S3RE_ORIGINAL_VTABLE(static_cast<CThread*>(this), kCWindowedApp_thread);
    S3RE_ORIGINAL_VTABLE(static_cast<CWin32Handle*>(this), kCWindowedApp_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCWindowedApp_queue);
}

// (The thread bag deletes the threads still in it.)
CGameApp::~CGameApp() noexcept(false) {
    S3RE_PART_FUNCTION(GameApp_DestroyPart, 4);
    S3RE_ORIGINAL_VTABLE(this, kCGameApp);
    S3RE_ORIGINAL_VTABLE(static_cast<CThread*>(this), kCGameApp_thread);
    S3RE_ORIGINAL_VTABLE(static_cast<CWin32Handle*>(this), kCGameApp_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCGameApp_queue);
}

CGameAppDraw::~CGameAppDraw() noexcept(false) {
    S3RE_PART_FUNCTION(GameAppDraw_DestroyPart, 4);
    S3RE_ORIGINAL_VTABLE(this, kCGameAppDraw);
    S3RE_ORIGINAL_VTABLE(static_cast<CThread*>(this), kCGameAppDraw_thread);
    S3RE_ORIGINAL_VTABLE(static_cast<CWin32Handle*>(this), kCGameAppDraw_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<CMessageQueue*>(this), kCGameAppDraw_queue);
}

}  // namespace framework

// The destructors under their second names (S3RE_PART_FUNCTION). They get
// the CThread, whose virtual destructor they override; the original's (and
// so the hooked functions) its CWin32Handle part.
extern "C" {
S3RE_DESTROY_PART(CThread, MessagedThread_DestroyPart);
S3RE_DESTROY_PART(CThread, WindowedApp_DestroyPart);
S3RE_DESTROY_PART(CThread, GameApp_DestroyPart);
S3RE_DESTROY_PART(CThread, GameAppDraw_DestroyPart);
}

S3RE_HOOK(0x005b53d0, DirectX_CGameApp_Destructor, decltype(&DirectX_CGameApp_Destructor), Original_DirectX_CGameApp_Destructor,
          DirectX_CGameApp_Destructor);
S3RE_HOOK(0x005b8460, Win32_CWin32WaitableBag_CGameThread_Destructor, decltype(&Win32_CWin32WaitableBag_CGameThread_Destructor),
          Original_Win32_CWin32WaitableBag_CGameThread_Destructor, Win32_CWin32WaitableBag_CGameThread_Destructor);
S3RE_HOOK(0x00463020, Win32_CWin32WaitableBag_Waitable_Destructor, decltype(&Win32_CWin32WaitableBag_Waitable_Destructor),
          Original_Win32_CWin32WaitableBag_Waitable_Destructor, Win32_CWin32WaitableBag_Waitable_Destructor);
S3RE_HOOK(0x005b59d0, DirectX_CGameAppDraw_Destructor, decltype(&DirectX_CGameAppDraw_Destructor), Original_DirectX_CGameAppDraw_Destructor,
          DirectX_CGameAppDraw_Destructor);
S3RE_HOOK(0x0060f340, Win32_CMessagedThread_Destructor, decltype(&Win32_CMessagedThread_Destructor), Original_Win32_CMessagedThread_Destructor,
          Win32_CMessagedThread_Destructor);
S3RE_HOOK(0x0060f7c0, Win32_CWindowedApp_Destructor, decltype(&Win32_CWindowedApp_Destructor), Original_Win32_CWindowedApp_Destructor,
          Win32_CWindowedApp_Destructor);
using DestroyLinkFn = decltype(&WCValListBase_CGameThread_DestroyLink);
S3RE_HOOK(0x005b7ff0, WCValListBase_CGameThread_DestroyLink, DestroyLinkFn,
          Original_WCValListBase_CGameThread_DestroyLink, WCValListBase_CGameThread_DestroyLink);
S3RE_HOOK(0x005b8760, DirectX_CGameApp_DeletingDestructor, decltype(&DirectX_CGameApp_DeletingDestructor), Original_DirectX_CGameApp_DeletingDestructor,
          DirectX_CGameApp_DeletingDestructor);
S3RE_HOOK(0x005b8830, DirectX_CGameAppDraw_DeletingDestructor, decltype(&DirectX_CGameAppDraw_DeletingDestructor),
          Original_DirectX_CGameAppDraw_DeletingDestructor, DirectX_CGameAppDraw_DeletingDestructor);
S3RE_HOOK(0x005b9100, DirectX_CApplication_DeletingDestructor, decltype(&DirectX_CApplication_DeletingDestructor),
          Original_DirectX_CApplication_DeletingDestructor, DirectX_CApplication_DeletingDestructor);
S3RE_HOOK(0x00610210, Win32_CMessagedThread_DeletingDestructor, decltype(&Win32_CMessagedThread_DeletingDestructor),
          Original_Win32_CMessagedThread_DeletingDestructor, Win32_CMessagedThread_DeletingDestructor);
S3RE_HOOK(0x006102b0, Win32_CWindowedApp_DeletingDestructor, decltype(&Win32_CWindowedApp_DeletingDestructor),
          Original_Win32_CWindowedApp_DeletingDestructor, Win32_CWindowedApp_DeletingDestructor);
S3RE_HOOK(0x006101a0, Win32_CApplication_DeletingDestructor, decltype(&Win32_CApplication_DeletingDestructor),
          Original_Win32_CApplication_DeletingDestructor, Win32_CApplication_DeletingDestructor);

// Purpose: destructor of the game application: deletes every game thread
// still in its list, then the windowed-application part.
void __fastcall DirectX_CGameApp_Destructor(ThreadThis<CGameApp>* self, void* /*edx*/) {
    GameApp_DestroyPart(framework::ObjectOfHandle<CThread>(self));
}

// Purpose: destructor of the game application's thread list: deletes the
// threads still in it.
void __fastcall Win32_CWin32WaitableBag_CGameThread_Destructor(s3re::game::framework::CWin32WaitableBag<s3re::game::framework::CGameThread>* self, void* /*edx*/) {
    watcom::DestroyInPlace(self);
}

// Purpose: destructor of a bag of waitables (the menu's network thread
// waits on one): deletes the waitables still in it.
void __fastcall Win32_CWin32WaitableBag_Waitable_Destructor(s3re::game::framework::CWin32WaitableBag<s3re::game::framework::CWin32Waitable>* self, void* /*edx*/) {
    watcom::DestroyInPlace(self);
}

// Purpose: destructor of the drawing game application (then the game
// application's).
void __fastcall DirectX_CGameAppDraw_Destructor(ThreadThis<CGameAppDraw>* self, void* /*edx*/) {
    GameAppDraw_DestroyPart(framework::ObjectOfHandle<CThread>(self));
}

// Purpose: destructor of a thread with a message queue (deletes its
// "started" event).
void __fastcall Win32_CMessagedThread_Destructor(ThreadThis<CMessagedThread>* self, void* /*edx*/) {
    MessagedThread_DestroyPart(framework::ObjectOfHandle<CThread>(self));
}

// Purpose: destructor of a windowed application (its messaged-thread and
// application parts).
void __fastcall Win32_CWindowedApp_Destructor(ThreadThis<CWindowedApp>* self, void* /*edx*/) {
    WindowedApp_DestroyPart(framework::ObjectOfHandle<CThread>(self));
}

// Purpose: frees a link of the game-thread list (the list's own
// deallocator if it has one).
std::uint32_t __fastcall WCValListBase_CGameThread_DestroyLink(s3re::watcom::IsvSList* self, void* /*edx*/,
                                                               s3re::watcom::SLink* link) {
    using List = watcom::WCValListBase<framework::CGameThread*>;
    return static_cast<List*>(self)->List::DestroyLink(link);
}

// Purpose: deleting destructor of the game application.
s3re::game::framework::CGameApp* __fastcall DirectX_CGameApp_DeletingDestructor(s3re::game::framework::ThreadThis<s3re::game::framework::CGameApp>* self, void* /*edx*/,
                                                         std::uint32_t flags) {
    S3RE_CALL(kGameAppDestroy, DirectX_CGameApp_Destructor)(self, nullptr);
    return DestroyVirtualBases(self, flags, kWithQueue);
}

// Purpose: deleting destructor of the drawing game application.
s3re::game::framework::CGameAppDraw* __fastcall DirectX_CGameAppDraw_DeletingDestructor(s3re::game::framework::ThreadThis<s3re::game::framework::CGameAppDraw>* self, void* /*edx*/,
                                                                 std::uint32_t flags) {
    S3RE_CALL(kGameAppDrawDestroy, DirectX_CGameAppDraw_Destructor)(self, nullptr);
    return DestroyVirtualBases(self, flags, kWithQueue);
}

// Purpose: destructor of the DirectX application (nothing of its own: the
// original is a thunk to CWindowedApp's, `this` moved by -4 to its place).
void __fastcall DirectX_CApplication_Destructor(ThreadThis<CDirectXApplication>* self, void* /*edx*/) {
    S3RE_CALL(kWindowedAppDestroy, Win32_CWindowedApp_Destructor)(
        framework::ThreadPlace<CWindowedApp>(framework::ObjectFromThread(self)), nullptr);
}
S3RE_FOLDED(0x005b53c0, msvc6::AdjustorThunk_5b53c0, DirectX_CApplication_Destructor);

// Purpose: deleting destructor of the DirectX application (its destructor is
// CWindowedApp's, through a thunk that moves `this` by -4).
s3re::game::framework::CDirectXApplication* __fastcall DirectX_CApplication_DeletingDestructor(s3re::game::framework::ThreadThis<s3re::game::framework::CDirectXApplication>* self,
                                                                        void* /*edx*/, std::uint32_t flags) {
    S3RE_CALL(kDirectXApplicationDestroy, DirectX_CApplication_Destructor)(self, nullptr);
    return DestroyVirtualBases(self, flags, kWithQueue);
}

// Purpose: deleting destructor of a thread with a message queue.
s3re::game::framework::CMessagedThread* __fastcall Win32_CMessagedThread_DeletingDestructor(s3re::game::framework::ThreadThis<s3re::game::framework::CMessagedThread>* self,
                                                                     void* /*edx*/, std::uint32_t flags) {
    S3RE_CALL(kMessagedThreadDestroy, Win32_CMessagedThread_Destructor)(self, nullptr);
    return DestroyVirtualBases(self, flags, kWithQueue);
}

// Purpose: deleting destructor of a windowed application.
s3re::game::framework::CWindowedApp* __fastcall Win32_CWindowedApp_DeletingDestructor(s3re::game::framework::ThreadThis<s3re::game::framework::CWindowedApp>* self, void* /*edx*/,
                                                               std::uint32_t flags) {
    S3RE_CALL(kWindowedAppDestroy, Win32_CWindowedApp_Destructor)(self, nullptr);
    return DestroyVirtualBases(self, flags, kWithQueue);
}

// Purpose: deleting destructor of the Win32 application.
s3re::game::framework::CApplication* __fastcall Win32_CApplication_DeletingDestructor(s3re::game::framework::ThreadThis<s3re::game::framework::CApplication>* self, void* /*edx*/,
                                                               std::uint32_t flags) {
    S3RE_CALL(kApplicationDestroy, Win32_CApplication_Destroy)(self, nullptr);
    return DestroyVirtualBases(self, flags, !kWithQueue);
}

}  // namespace s3re::game

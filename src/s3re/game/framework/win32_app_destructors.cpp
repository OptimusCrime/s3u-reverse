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
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"
#include "game/debug_log.h"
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
std::uint32_t __fastcall WCIsvListBase_Destroy(s3re::watcom::IsvSList* self, void* /*edx*/);  // framework/framework_small.cpp
void __fastcall Win32_CObject_Destroy(s3re::game::framework::CObject* self, void* /*edx*/);           // framework/win32_classes.cpp
void __fastcall Win32_CThread_Destroy(s3re::game::framework::CWin32Handle* self, void*);          // framework/win32_thread_destructors.cpp
void __fastcall Win32_CApplication_Destroy(s3re::game::framework::ThreadThis<s3re::game::framework::CApplication>* self, void* /*edx*/);  // framework/win32_app_members.cpp

void __fastcall DirectX_CGameApp_Destructor(s3re::game::framework::ThreadThis<s3re::game::framework::CGameApp>* self, void* edx);
void __fastcall Win32_CWin32WaitableBag_CGameThread_Destructor(s3re::game::framework::CWaitableBag* self, void* edx);
void __fastcall Win32_CWin32WaitableBag_Waitable_Destructor(s3re::game::framework::CWaitableBag* self, void* edx);
void __fastcall DirectX_CGameAppDraw_Destructor(s3re::game::framework::ThreadThis<s3re::game::framework::CGameAppDraw>* self, void* edx);
void __fastcall Win32_CMessagedThread_Destructor(s3re::game::framework::ThreadThis<s3re::game::framework::CMessagedThread>* self, void* edx);
void __fastcall Win32_CWindowedApp_Destructor(s3re::game::framework::ThreadThis<s3re::game::framework::CWindowedApp>* self, void* edx);
std::uint32_t __fastcall WCValListBase_CGameThread_DestroyLink(s3re::game::framework::PtrSList* self, void* edx, s3re::watcom::SLink* link);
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

constexpr std::uintptr_t kObjectDestroy = 0x00610330;       // Win32::CObject::~CObject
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
constexpr std::uint32_t kLinkBytes = 8;
constexpr std::uint32_t kDeleteFlag = 1;  // the deleting destructors' "free the memory too"

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using framework::VirtualBase;
using framework::Vtordisp;

struct VirtualBaseVtables {
    std::uint32_t thread;
    std::uint32_t handle;
    std::uint32_t queue;
};

// The stores of the CThread / CMessageQueue parts' vtables (vbptr at
// `vbptr`).
void StoreVirtualBaseVtables(const std::int32_t* const* vbptr, const VirtualBaseVtables& vtables) {
    VirtualBase<framework::CThread>(vbptr, 1)->vtable = vtables.thread;
    VirtualBase<framework::CThread>(vbptr, 1)->handle.vtable = vtables.handle;
    VirtualBase<framework::CMessageQueue>(vbptr, 2)->vtable = vtables.queue;
}

// The vtordisp before the virtual base of `entry`: the entry minus
// `distance`.
void StoreVtordisp(const std::int32_t* const* vbptr, int entry, std::int32_t distance) {
    Vtordisp(vbptr, entry) = (*vbptr)[entry] - distance;
}

// A WCPtrSList link.
using Link = watcom::SLink;

// The list's slot 1 (base_destroy_link) with EDI as the original has it at
// that call: base_destroy_link calls the elements' (empty) destructor,
// folded into DebugLog, whose "format" is then the EDI it pushed (the list
// in ~CGameApp, the thread in ~CWin32WaitableBag). Nothing reads it; the
// emulator records DebugLog arguments, so ours passes the same.
std::uint32_t CallDestroyLink(std::uintptr_t function, framework::PtrSList* list, watcom::SLink* link,
                              void* ediValue) {
    std::uint32_t result = 0;
    __asm {
        push edi
        mov edi, ediValue
        mov ecx, list
        push link
        call function
        mov result, eax
        pop edi
    }
    return result;
}

// The vtables of one instance of CWin32WaitableBag<T>.
struct BagVtables {
    std::uint32_t bag;        // the bag
    std::uint32_t list;       // its WCPtrSList<T> at +4
    std::uint32_t val_list;   // the list as WCValListBase
    std::uint32_t isv_list;   // the list as WCIsvSListBase
};
const BagVtables kGameThreadBagVtables{vtables::kGameThreadBag, vtables::kGameThreadPtrSList,
                                           vtables::kWCValListBase_CGameThreadP,
                                           vtables::kWCIsvSListBase_CGameThreadP};
const BagVtables kWaitableBagVtables{vtables::kCWin32WaitableBag, vtables::kWaitablePtrSList,
                                         vtables::kWaitableValListBase, vtables::kWaitableIsvSListBase};

// ~CWin32WaitableBag<T> on `bag` (CGameThread's is also inlined into
// ~CGameApp; `ediIsList`: see CallDestroyLink).
std::uint32_t DestroyThreadBag(framework::CWaitableBag* bag, bool ediIsList,
                               const BagVtables& bagVtables = kGameThreadBagVtables) {
    bag->vtable = bagVtables.bag;
    framework::PtrSList* const list = &bag->waitables;
    list->vtable = bagVtables.list;
    while (list->last != nullptr) {
        Link* const link = list->Get(0);
        if (link == nullptr) {
            continue;
        }
        auto* const waitable = static_cast<framework::CWaitable*>(link->element);
        const auto destroyLink = reinterpret_cast<const std::uintptr_t*>(list->vtable)[1];
        CallDestroyLink(destroyLink, list, link, ediIsList ? static_cast<void*>(list) : waitable);
        if (waitable != nullptr) {
            waitable->handle.Virtual().DeletingDestructor(kDeleteFlag);
        }
    }
    list->ClearAndDestroy();
    // (the compiler's null check: the list of a null bag would be null)
    framework::PtrSList* const base = bag != nullptr ? list : nullptr;
    base->vtable = bagVtables.val_list;
    if (base->last != nullptr) {
        watcom::ErrorHook(base);
        base->ClearAndDestroy();
    }
    base->vtable = bagVtables.isv_list;
    const std::uint32_t eax = base->Destroy();
    bag->Destroy();
    return eax;
}

// The rest of a deleting destructor after the class's destructor: the
// CMessageQueue part's ~CObject (if the class has one), ~CThread, then the
// memory if `flags` bit 0. EAX = the object.
template <typename Object>
Object* DestroyVirtualBases(ThreadThis<Object>* self, std::uint32_t flags, bool withQueue) {
    Object* const object = framework::ObjectFromThread(self);
    if (withQueue) {
        S3RE_CALL(kObjectDestroyThunk, Win32_CObject_Destroy)(framework::QueuePartOf(object), nullptr);
    }
    S3RE_CALL(kThreadDestroy, Win32_CThread_Destroy)(self, nullptr);
    if ((flags & kDeleteFlag) != 0) {
        msvc6::GameOperatorDelete(object);
    }
    return object;
}

constexpr bool kWithQueue = true;

}  // namespace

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
void __fastcall DirectX_CGameApp_Destructor(s3re::game::framework::ThreadThis<s3re::game::framework::CGameApp>* self, void* /*edx*/) {
    CGameApp* const app = framework::ObjectFromThread(self);
    const std::int32_t* const* const vbptr = &app->CApplication::vbtable;
    app->CApplication::vtable = vtables::kCGameApp;
    StoreVirtualBaseVtables(vbptr, {vtables::kCGameApp_thread, vtables::kCGameApp_handle, vtables::kCGameApp_queue});
    StoreVtordisp(vbptr, 1, 0x3c);
    StoreVtordisp(vbptr, 2, 0x68);
    DestroyThreadBag(&app->threads, /*ediIsList=*/true);
    S3RE_CALL(kWindowedAppDestroy, Win32_CWindowedApp_Destructor)(framework::ThreadPlace<CWindowedApp>(app), nullptr);
}

// Purpose: destructor of the game application's thread list: deletes the
// threads still in it.
void __fastcall Win32_CWin32WaitableBag_CGameThread_Destructor(s3re::game::framework::CWaitableBag* self, void* /*edx*/) {
    DestroyThreadBag(self, /*ediIsList=*/false);
}

// Purpose: destructor of a bag of waitables (the menu's network thread
// waits on one): deletes the waitables still in it.
void __fastcall Win32_CWin32WaitableBag_Waitable_Destructor(s3re::game::framework::CWaitableBag* self, void* /*edx*/) {
    DestroyThreadBag(self, /*ediIsList=*/false, kWaitableBagVtables);
}

// Purpose: destructor of the drawing game application (then the game
// application's).
void __fastcall DirectX_CGameAppDraw_Destructor(s3re::game::framework::ThreadThis<s3re::game::framework::CGameAppDraw>* self, void* /*edx*/) {
    CGameAppDraw* const app = framework::ObjectFromThread(self);
    const std::int32_t* const* const vbptr = &app->CApplication::vbtable;
    app->CApplication::vtable = vtables::kCGameAppDraw;
    StoreVirtualBaseVtables(vbptr, {vtables::kCGameAppDraw_thread, vtables::kCGameAppDraw_handle,
                                    vtables::kCGameAppDraw_queue});
    StoreVtordisp(vbptr, 1, 0x44);
    StoreVtordisp(vbptr, 2, 0x70);
    S3RE_CALL(kGameAppDestroy, DirectX_CGameApp_Destructor)(framework::ThreadPlace<CGameApp>(app), nullptr);
}

// Purpose: destructor of a thread with a message queue (deletes its
// "started" event).
void __fastcall Win32_CMessagedThread_Destructor(s3re::game::framework::ThreadThis<s3re::game::framework::CMessagedThread>* self, void* /*edx*/) {
    CMessagedThread* const thread = framework::ObjectFromThread(self);
    const std::int32_t* const* const vbptr = &thread->vbtable;
    StoreVirtualBaseVtables(vbptr, {vtables::kCMessagedThread_thread, vtables::kCMessagedThread_handle,
                                    vtables::kCMessagedThread_queue});
    StoreVtordisp(vbptr, 1, 0xc);
    framework::CEvent* const event = thread->startedEvent;
    if (event == nullptr) {
        return;
    }
    event->handle.Virtual().DeletingDestructor(kDeleteFlag);
}

// Purpose: destructor of a windowed application (its messaged-thread and
// application parts).
void __fastcall Win32_CWindowedApp_Destructor(s3re::game::framework::ThreadThis<s3re::game::framework::CWindowedApp>* self, void* /*edx*/) {
    CWindowedApp* const app = framework::ObjectFromThread(self);
    const std::int32_t* const* const vbptr = &app->CApplication::vbtable;
    app->CApplication::vtable = vtables::kCWindowedApp;
    StoreVirtualBaseVtables(vbptr, {vtables::kCWindowedApp_thread, vtables::kCWindowedApp_handle,
                                    vtables::kCWindowedApp_queue});
    StoreVtordisp(vbptr, 1, 0x1c);
    StoreVtordisp(vbptr, 2, 0x48);
    // (the conversion to the base at +0xc keeps a null object null)
    S3RE_CALL(0x0060f340, Win32_CMessagedThread_Destructor)(
        framework::ThreadPlace(static_cast<CMessagedThread*>(app)), nullptr);
    S3RE_CALL(kApplicationDestroy, Win32_CApplication_Destroy)(framework::ThreadPlace<CApplication>(app), nullptr);
}

// Purpose: frees a link of the game-thread list (the list's own
// deallocator if it has one).
std::uint32_t __fastcall WCValListBase_CGameThread_DestroyLink(s3re::game::framework::PtrSList* self, void* /*edx*/,
                                                               s3re::watcom::SLink* link) {
    if (link == nullptr) {
        return 0;  // the original leaves the caller's EAX (ignored)
    }
    S3RE_CALL(0x00428720, EmptyDestructor)(link, nullptr);
    const auto deallocator = self->deallocator;
    if (deallocator != nullptr) {
        return deallocator(link, kLinkBytes);
    }
    return msvc6::GameOperatorDelete(link);  // the game's operator delete (EAX: its)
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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// One static arena holds the object, its virtual-base table (entries near
// the real ones, sometimes off), a thread list of 0..4 links (ring) with
// threads whose CWin32Handle part has a fake vtable, and the started event.
// Stubbed (recorded, ECX relative to the arena): every destructor these
// call (~CObject, its thunk, ~CThread, ~CGameApp / ~CWindowedApp /
// ~CMessagedThread / ~CApplication where they are the callee), the list's
// get / clearAndDestroy / ~WCIsvListBase, the error hook, the element
// destructor and operator delete; get takes the first link of the ring for
// real (an effect), the list's slot 1 is a fake. Compared: EAX, the calls,
// the fake-slot log and the arena.

namespace {

void Store(std::uint8_t* at, std::uint32_t value) { std::memcpy(at, &value, sizeof(value)); }
std::uint32_t Load(const std::uint8_t* at) {
    std::uint32_t value;
    std::memcpy(&value, at, sizeof(value));
    return value;
}

constexpr std::size_t kArenaBytes = 0x300;
alignas(16) std::uint8_t g_arena[kArenaBytes];
std::vector<std::uint32_t>* g_log = nullptr;
constexpr std::uint32_t kObjectAt = 0x40;
constexpr std::uint32_t kVbtableAt = 0x10;
constexpr std::uint32_t kLinksAt = 0x180;
constexpr std::uint32_t kThreadsAt = 0x200;
constexpr std::uint32_t kEventAt = 0x2c0;

std::uint32_t ArenaOffset(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p) - reinterpret_cast<std::uintptr_t>(g_arena));
}

std::uint32_t __fastcall FakeDeleting(void* self, void*, std::uint32_t flags) {
    g_log->insert(g_log->end(), {0x500, ArenaOffset(self), flags});
    return 0x5000 + ArenaOffset(self);
}
void* const kFakeHandleVtable[] = {reinterpret_cast<void*>(&FakeDeleting)};

// operator delete while a case runs: arena blocks are recorded (in a fixed
// array: the DLL's own heap goes through the game's allocator too, so a
// recording stub that allocates would recurse), everything else is freed
// (the CRT's free 0x621b7e, which 0x61e4ef calls).
std::uint32_t g_deleted[8];
std::uint32_t g_deletedCount = 0;
void __cdecl FakeOperatorDelete(void* block) {
    const auto at = reinterpret_cast<std::uintptr_t>(block);
    const auto base = reinterpret_cast<std::uintptr_t>(g_arena);
    if (at >= base && at < base + kArenaBytes) {
        if (g_deletedCount < 8) {
            g_deleted[g_deletedCount] = static_cast<std::uint32_t>(at - base);
        }
        ++g_deletedCount;
        return;
    }
    S3RE_CALL(0x00621b7e, msvc6::HostCrt_Free)(block);
}

using AppDestroyFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using AppDeletingFn = std::uintptr_t(__fastcall*)(void* self, void* edx, std::uint32_t flags);
using LinkFn = std::uint32_t(__fastcall*)(void* self, void* edx, void* link);

struct Functions {
    AppDestroyFn gameApp, bag, gameAppDraw, messaged, windowedApp, waitableBag;
    LinkFn destroyLink;
    AppDeletingFn deleting[6];
};

Functions Originals() {
    return {test::AnyFunction(Original_DirectX_CGameApp_Destructor),
            test::AnyFunction(Original_Win32_CWin32WaitableBag_CGameThread_Destructor),
            test::AnyFunction(Original_DirectX_CGameAppDraw_Destructor),
            test::AnyFunction(Original_Win32_CMessagedThread_Destructor),
            test::AnyFunction(Original_Win32_CWindowedApp_Destructor),
            test::AnyFunction(Original_Win32_CWin32WaitableBag_Waitable_Destructor),
            test::AnyFunction(Original_WCValListBase_CGameThread_DestroyLink),
            {test::AnyFunction(Original_DirectX_CGameApp_DeletingDestructor), test::AnyFunction(Original_DirectX_CGameAppDraw_DeletingDestructor),
             test::AnyFunction(Original_DirectX_CApplication_DeletingDestructor), test::AnyFunction(Original_Win32_CMessagedThread_DeletingDestructor),
             test::AnyFunction(Original_Win32_CWindowedApp_DeletingDestructor), test::AnyFunction(Original_Win32_CApplication_DeletingDestructor)}};
}

Functions Ours() {
    return {test::AnyFunction(&DirectX_CGameApp_Destructor),
            test::AnyFunction(&Win32_CWin32WaitableBag_CGameThread_Destructor),
            test::AnyFunction(&DirectX_CGameAppDraw_Destructor),
            test::AnyFunction(&Win32_CMessagedThread_Destructor),
            test::AnyFunction(&Win32_CWindowedApp_Destructor),
            test::AnyFunction(&Win32_CWin32WaitableBag_Waitable_Destructor),
            test::AnyFunction(&WCValListBase_CGameThread_DestroyLink),
            {test::AnyFunction(&DirectX_CGameApp_DeletingDestructor), test::AnyFunction(&DirectX_CGameAppDraw_DeletingDestructor),
             test::AnyFunction(&DirectX_CApplication_DeletingDestructor), test::AnyFunction(&Win32_CMessagedThread_DeletingDestructor),
             test::AnyFunction(&Win32_CWindowedApp_DeletingDestructor), test::AnyFunction(&Win32_CApplication_DeletingDestructor)}};
}

struct CaseInput {
    std::uint32_t op;
    std::uint32_t flags;
    alignas(4) std::uint8_t arena[kArenaBytes];
};

struct Outcome {
    std::uint32_t eax = 0;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    std::uint8_t arena[kArenaBytes];
};

// (The list's vtable is the real 0x65c8dc once the bag destructor stored
// it; its slot 1, base_destroy_link 0x5b7ff0, is stubbed.)
Outcome RunCase(const Functions& f, const CaseInput& in) {
    Outcome out;
    std::memcpy(g_arena, in.arena, kArenaBytes);
    g_log = &out.log;
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(g_arena));
        stubs.Install<0, kObjectDestroy>();
        stubs.Install<0, kObjectDestroyThunk>();
        stubs.Install<0, kThreadDestroy>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x7101u; });
        stubs.Install<0, kListClearAndDestroy>();
        stubs.Install<0, kListBaseDestroy>([](CGameData*, std::uint32_t self, const std::uint32_t*) {
            return 0x7200u + self;
        });
        stubs.Install<0, kErrorHook>();
        stubs.Install<0, kElementDestroy>();
        stubs.Install<1, 0x005b7ff0>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x7300u; });
        // get(0): unlink the first link of the ring (as 0x60b500 does).
        stubs.Install<1, kListGet>([](CGameData* world, std::uint32_t self, const std::uint32_t*) {
            auto* const list = reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uintptr_t>(world) + self);
            auto* const last = reinterpret_cast<Link*>(static_cast<std::uintptr_t>(Load(list + 8)));
            if (last == nullptr) {
                return 0u;
            }
            Link* const first = last->next;
            if (first == last) {
                Store(list + 8, 0);
            } else {
                last->next = first->next;
            }
            Store(list + 0xc, Load(list + 0xc) - 1);
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(first));
        });
        if (in.op != 0) {
            stubs.Install<0, kGameAppDestroy>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x7401u; });
        }
        if (in.op != 4) {
            stubs.Install<0, kWindowedAppDestroy>([](CGameData*, std::uint32_t, const std::uint32_t*) {
                return 0x7402u;
            });
        }
        if (in.op != 3) {
            stubs.Install<0, kMessagedThreadDestroy>([](CGameData*, std::uint32_t, const std::uint32_t*) {
                return 0x7403u;
            });
        }
        if (in.op != 2) {
            stubs.Install<0, kGameAppDrawDestroy>([](CGameData*, std::uint32_t, const std::uint32_t*) {
                return 0x7404u;
            });
        }
        stubs.Install<0, kApplicationDestroy>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x7405u; });
        g_deletedCount = 0;
        test::PatchJump(0x0061e4ef, reinterpret_cast<const void*>(&FakeOperatorDelete));
        std::uint8_t* const object = g_arena + kObjectAt;
        switch (in.op) {
            case 0: out.eax = f.gameApp(object + 0x44, nullptr); break;
            case 1: out.eax = f.bag(object + 0x20, nullptr); break;
            case 2: out.eax = f.gameAppDraw(object + 0x4c, nullptr); break;
            case 3: out.eax = f.messaged(object + 0x10, nullptr); break;
            case 4: out.eax = f.windowedApp(object + 0x24, nullptr); break;
            case 11: out.eax = f.waitableBag(object + 0x20, nullptr); break;
            default: {
                static constexpr std::uint32_t kSelf[] = {0x44, 0x4c, 0x28, 0x10, 0x24, 0x14};
                const std::uint32_t k = in.op - 5;
                const std::uintptr_t r = f.deleting[k](object + kSelf[k], nullptr, in.flags);
                out.eax = static_cast<std::uint32_t>(r - reinterpret_cast<std::uintptr_t>(g_arena));
                break;
            }
        }
        test::UnpatchJump(0x0061e4ef);
        out.calls = stubs.Take();
        out.log.push_back(0xDE1E7E00u + g_deletedCount);
        out.log.insert(out.log.end(), g_deleted, g_deleted + (g_deletedCount < 8 ? g_deletedCount : 8));
    }
    g_log = nullptr;
    std::memcpy(out.arena, g_arena, kArenaBytes);
    return out;
}

void RandomInput(test::Rng& rng, CaseInput& in) {
    in.op = rng.Below(12);
    in.flags = rng.Chance(1, 2) ? rng.Below(4) : rng.Next32();
    rng.Fill(in.arena, kArenaBytes);
    const auto base = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_arena));
    auto put = [&](std::uint32_t at, std::uint32_t value) { std::memcpy(in.arena + at, &value, 4); };
    // The vbptr (at +0 for CMessagedThread, +4 for the others) and its table.
    const std::uint32_t vbptrAt = in.op == 3 ? kObjectAt : kObjectAt + 4;
    put(vbptrAt, base + kVbtableAt);
    put(kVbtableAt, 0xFFFFFFFCu);
    put(kVbtableAt + 4, 0x3c + 4 * rng.Below(8));
    put(kVbtableAt + 8, 0x68 + 4 * rng.Below(8));
    // The thread bag's list (at the object + 0x24, or the bag + 4).
    const std::uint32_t list = kObjectAt + 0x24;  // the bag (+0x20) + 4
    const std::uint32_t count = rng.Below(5);
    put(list + 8, count == 0 ? 0 : base + kLinksAt + 8 * (count - 1));
    put(list + 0xc, count);
    for (std::uint32_t i = 0; i < count; ++i) {
        put(kLinksAt + 8 * i, base + kLinksAt + 8 * ((i + 1) % count));
        put(kLinksAt + 8 * i + 4, rng.Chance(1, 8) ? 0 : base + kThreadsAt + 0x10 * i);
        put(kThreadsAt + 0x10 * i + 4, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(kFakeHandleVtable)));
    }
    // The started event (+4 of a CMessagedThread).
    if (in.op == 3) {
        put(kObjectAt + 4, rng.Chance(1, 3) ? 0 : base + kEventAt);
        put(kEventAt + 4, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(kFakeHandleVtable)));
    }
}

bool CompareOnce(test::Context& ctx, const Functions& ours, int index) {
    CaseInput in;
    RandomInput(ctx.rng(), in);
    const Outcome a = RunCase(Originals(), in);
    const Outcome b = RunCase(ours, in);
    // (the bag's EAX is 0x60b5a0's passed through ~CObject, which a stub
    // can't pass through; the emulator spec compares it)
    bool same = in.op == 1 || in.op == 11 || S3RE_EXPECT_EQ(a.eax, b.eax);
    same &= S3RE_EXPECT(a.log == b.log);
    same &= S3RE_EXPECT(a.calls == b.calls);
    same &= S3RE_EXPECT_MEM_EQ(a.arena, b.arena, kArenaBytes);
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "  case %d, op %u", index, in.op);
    }
    return same;
}

bool CompareDestroyLink(test::Context& ctx, LinkFn ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        std::vector<test::StubCall> callsA, callsB;
        std::uint32_t eaxA = 0, eaxB = 0;
        const bool withLink = !ctx.rng().Chance(1, 4);
        const bool withDeallocator = ctx.rng().Chance(1, 2);
        for (int run = 0; run < 2; ++run) {
            std::memset(g_arena, 0, kArenaBytes);
            test::CalleeStubs stubs;
            stubs.SetWorld(reinterpret_cast<CGameData*>(g_arena));
            stubs.Install<0, kElementDestroy>();
            g_deletedCount = 0;
            test::PatchJump(0x0061e4ef, reinterpret_cast<const void*>(&FakeOperatorDelete));
            using DeallocatorFn = std::uint32_t(__fastcall*)(void* link, std::uint32_t size);
            static const DeallocatorFn kDeallocator = [](void* link, std::uint32_t size) -> std::uint32_t {
                return ArenaOffset(link) * 16 + size;
            };
            if (withDeallocator) {
                Store(g_arena + 0x14, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(kDeallocator)));
            }
            void* const link = withLink ? g_arena + 0x80 : nullptr;
            const std::uint32_t eax = (run == 0 ? test::AnyFunction(Original_WCValListBase_CGameThread_DestroyLink) : ours)(
                g_arena, nullptr, link);
            test::UnpatchJump(0x0061e4ef);
            (run == 0 ? eaxA : eaxB) = eax;
            (run == 0 ? callsA : callsB) = stubs.Take();
            (run == 0 ? callsA : callsB).push_back({0x0061e4ef, g_deletedCount, {g_deleted[0]}});
        }
        bool same = S3RE_EXPECT(callsA == callsB);
        if (withLink && withDeallocator) {  // (operator delete's EAX: the fake's is undefined)
            same &= S3RE_EXPECT_EQ(eaxA, eaxB);
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  destroy link case %d", i);
            return false;
        }
    }
    return true;
}

void Compare(test::Context& ctx, const Functions& ours, int cases) {
    if (!CompareDestroyLink(ctx, ours.destroyLink, 200)) {
        return;
    }
    for (int i = 0; i < cases; ++i) {
        if (!CompareOnce(ctx, ours, i)) {
            return;
        }
    }
}

std::uint32_t __fastcall WrongMessagedDestructor(void* self, void* edx) {
    auto* const place = static_cast<ThreadThis<CMessagedThread>*>(self);
    Win32_CMessagedThread_Destructor(place, edx);
    StoreVtordisp(&framework::ObjectFromThread(place)->vbtable, 1, 0x10);  // wrong: the vtordisp distance
    return 0;
}

std::uintptr_t __fastcall WrongDeleting(void* self, void* /*edx*/, std::uint32_t flags) {
    auto* const place = static_cast<ThreadThis<CGameApp>*>(self);
    DirectX_CGameApp_Destructor(place, nullptr);
    return reinterpret_cast<std::uintptr_t>(DestroyVirtualBases(place, flags, !kWithQueue));  // wrong: no queue part
}

}  // namespace

S3RE_TEST(Win32AppDestructors_MatchOriginal) {
    Compare(ctx, Ours(), 20000);
}

S3RE_TEST(Win32AppDestructors_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Functions wrong = Ours();
        wrong.deleting[0] = &WrongDeleting;
        Compare(probe, wrong, 2000);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Functions wrong = Ours();
        wrong.messaged = &WrongMessagedDestructor;
        Compare(probe, wrong, 2000);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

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

#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"
#include "game/debug_log.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct SLink;
struct IsvSList;
SLink* __fastcall WCIsvSListBase_Get(IsvSList* self, void* /*edx*/, std::int32_t index);  // ../watcom/isv_slist.cpp
std::uint32_t __fastcall WCIsvSListBase_ClearAndDestroy(IsvSList* self, void* /*edx*/);   // ../watcom/isv_slist.cpp
}  // namespace s3re::watcom

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __cdecl JmpThunk_5befd0();  // ../msvc6/thunks_adjustor.cpp
void HostCrt_Free();             // ../msvc6/host_crt_heap.cpp (the host's free, a naked function)
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void NoOp();                                                                // ai/ai_constant_slots.cpp
std::uint32_t __fastcall WCIsvListBase_Destroy(void* self, void* /*edx*/);  // framework/framework_small.cpp
void __fastcall Win32_CObject_Destroy(void* self, void* /*edx*/);           // framework/win32_classes.cpp
std::uint32_t __fastcall Win32_CThread_Destroy(void* self, void*);          // framework/win32_thread_destructors.cpp
std::uint32_t __fastcall Win32_CWindowedApp_Destructor(void* self,
                                                       void* /*edx*/);           // framework/win32_app_destructors.cpp
std::uint32_t __fastcall Win32_CApplication_Destroy(void* self, void* /*edx*/);  // framework/win32_app_members.cpp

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

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Arg1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

template <typename Fn>
Fn CallAt(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}

std::uint8_t* Bytes(void* p) { return static_cast<std::uint8_t*>(p); }

void Store(std::uint8_t* at, std::uint32_t value) { std::memcpy(at, &value, sizeof(value)); }
std::uint32_t Load(const std::uint8_t* at) {
    std::uint32_t value;
    std::memcpy(&value, at, sizeof(value));
    return value;
}

// The virtual-base table entry of the vbptr at `vbptr` (re-read each time).
std::int32_t Entry(const std::uint8_t* vbptr, int index) {
    const auto* table = reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(Load(vbptr)));
    return table[index];
}

struct VirtualBaseVtables {
    std::uint32_t thread;
    std::uint32_t handle;
    std::uint32_t queue;
};

// The stores of the CThread / CMessageQueue parts' vtables (vbptr at
// `vbptr`).
void StoreVirtualBaseVtables(std::uint8_t* vbptr, const VirtualBaseVtables& vtables) {
    Store(vbptr + Entry(vbptr, 1), vtables.thread);
    Store(vbptr + Entry(vbptr, 1) + 4, vtables.handle);
    Store(vbptr + Entry(vbptr, 2), vtables.queue);
}

// A vtordisp: the dword before the virtual base of `entry` gets the entry
// minus `distance`.
void StoreVtordisp(std::uint8_t* vbptr, int entry, std::int32_t distance) {
    const std::int32_t offset = Entry(vbptr, entry);
    Store(vbptr - 4 + offset, static_cast<std::uint32_t>(offset - distance));
}

// A WCPtrSList link.
struct Link {
    Link* next;
    void* element;
};

// The list's slot 1 (base_destroy_link) with EDI as the original has it at
// that call: base_destroy_link calls the elements' (empty) destructor,
// folded into DebugLog, whose "format" is then the EDI it pushed (the list
// in ~CGameApp, the thread in ~CWin32WaitableBag). Nothing reads it; the
// emulator records DebugLog arguments, so ours passes the same.
std::uint32_t CallDestroyLink(std::uintptr_t function, void* list, void* link, void* ediValue) {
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

// ~CWin32WaitableBag<T> on the bag at `bag` (CGameThread's is also inlined
// into ~CGameApp; `ediIsList`: see CallDestroyLink).
std::uint32_t DestroyThreadBag(std::uint8_t* bag, bool ediIsList, const BagVtables& bagVtables = kGameThreadBagVtables) {
    Store(bag, bagVtables.bag);
    std::uint8_t* const list = bag + 4;
    Store(list, bagVtables.list);
    while (Load(list + 8) != 0) {
        auto* const link = reinterpret_cast<Link*>(
            static_cast<std::uintptr_t>(S3RE_CALL_AS(kListGet, watcom::WCIsvSListBase_Get, Arg1Fn)(list, nullptr, 0)));
        if (link == nullptr) {
            continue;
        }
        std::uint8_t* const thread = static_cast<std::uint8_t*>(link->element);
        const auto destroyLink = reinterpret_cast<std::uintptr_t>(
            reinterpret_cast<void* const*>(static_cast<std::uintptr_t>(Load(list)))[1]);
        CallDestroyLink(destroyLink, list, link, ediIsList ? list : thread);
        if (thread != nullptr) {
            void* const handlePart = thread + 4;
            const auto deleting = reinterpret_cast<Arg1Fn>(*reinterpret_cast<void* const*>(
                static_cast<std::uintptr_t>(Load(thread + 4))));
            deleting(handlePart, nullptr, 1);
        }
    }
    S3RE_CALL_AS(kListClearAndDestroy, watcom::WCIsvSListBase_ClearAndDestroy, ThisFn)(list, nullptr);
    // (the compiler's null check: the list of a null bag would be null)
    std::uint8_t* const base = bag != nullptr ? list : nullptr;
    Store(base, bagVtables.val_list);
    if (Load(base + 8) != 0) {
        S3RE_CALL_AS(kErrorHook, NoOp, ThisFn)(base, nullptr);
        S3RE_CALL_AS(kListClearAndDestroy, watcom::WCIsvSListBase_ClearAndDestroy, ThisFn)(base, nullptr);
    }
    Store(base, bagVtables.isv_list);
    const std::uint32_t eax = S3RE_CALL_AS(kListBaseDestroy, WCIsvListBase_Destroy, ThisFn)(base, nullptr);
    S3RE_CALL_AS(kObjectDestroy, Win32_CObject_Destroy, ThisFn)(bag, nullptr);
    return eax;
}

std::uintptr_t VirtualBaseDeletingDestructor(void* self, std::uint32_t flags, std::uint32_t objectOffset,
                                             std::uintptr_t destructor, std::uint32_t queuePart) {
    std::uint8_t* const object = Bytes(self) - objectOffset;
    CallAt<ThisFn>(destructor)(self, nullptr);
    if (queuePart != 0) {
        S3RE_CALL_AS(kObjectDestroyThunk, msvc6::JmpThunk_5befd0, ThisFn)(object + queuePart, nullptr);
    }
    S3RE_CALL_AS(kThreadDestroy, Win32_CThread_Destroy, ThisFn)(self, nullptr);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(object);
    }
    return reinterpret_cast<std::uintptr_t>(object);
}

}  // namespace

using AppDestroyFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using AppDeletingFn = std::uintptr_t(__fastcall*)(void* self, void* edx, std::uint32_t flags);
using DestroyLinkFn = std::uint32_t(__fastcall*)(void* self, void* edx, void* link);

std::uint32_t __fastcall DirectX_CGameApp_Destructor(void* self, void* edx);
std::uint32_t __fastcall Win32_CWin32WaitableBag_CGameThread_Destructor(void* self, void* edx);
std::uint32_t __fastcall Win32_CWin32WaitableBag_Waitable_Destructor(void* self, void* edx);
std::uint32_t __fastcall DirectX_CGameAppDraw_Destructor(void* self, void* edx);
std::uint32_t __fastcall Win32_CMessagedThread_Destructor(void* self, void* edx);
std::uint32_t __fastcall Win32_CWindowedApp_Destructor(void* self, void* edx);
std::uint32_t __fastcall WCValListBase_CGameThread_DestroyLink(void* self, void* edx, void* link);
std::uintptr_t __fastcall DirectX_CGameApp_DeletingDestructor(s3re::game::framework::GameAppView* self, void* edx, std::uint32_t flags);
std::uintptr_t __fastcall DirectX_CGameAppDraw_DeletingDestructor(s3re::game::framework::GameAppView* self, void* edx, std::uint32_t flags);
std::uintptr_t __fastcall DirectX_CApplication_DeletingDestructor(void* self, void* edx, std::uint32_t flags);
std::uintptr_t __fastcall Win32_CMessagedThread_DeletingDestructor(void* self, void* edx, std::uint32_t flags);
std::uintptr_t __fastcall Win32_CWindowedApp_DeletingDestructor(void* self, void* edx, std::uint32_t flags);
std::uintptr_t __fastcall Win32_CApplication_DeletingDestructor(void* self, void* edx, std::uint32_t flags);

S3RE_HOOK(0x005b53d0, DirectX_CGameApp_Destructor, AppDestroyFn, Original_DirectX_CGameApp_Destructor,
          DirectX_CGameApp_Destructor);
S3RE_HOOK(0x005b8460, Win32_CWin32WaitableBag_CGameThread_Destructor, AppDestroyFn,
          Original_Win32_CWin32WaitableBag_CGameThread_Destructor, Win32_CWin32WaitableBag_CGameThread_Destructor);
S3RE_HOOK(0x00463020, Win32_CWin32WaitableBag_Waitable_Destructor, AppDestroyFn,
          Original_Win32_CWin32WaitableBag_Waitable_Destructor, Win32_CWin32WaitableBag_Waitable_Destructor);
S3RE_HOOK(0x005b59d0, DirectX_CGameAppDraw_Destructor, AppDestroyFn, Original_DirectX_CGameAppDraw_Destructor,
          DirectX_CGameAppDraw_Destructor);
S3RE_HOOK(0x0060f340, Win32_CMessagedThread_Destructor, AppDestroyFn, Original_Win32_CMessagedThread_Destructor,
          Win32_CMessagedThread_Destructor);
S3RE_HOOK(0x0060f7c0, Win32_CWindowedApp_Destructor, AppDestroyFn, Original_Win32_CWindowedApp_Destructor,
          Win32_CWindowedApp_Destructor);
S3RE_HOOK(0x005b7ff0, WCValListBase_CGameThread_DestroyLink, DestroyLinkFn,
          Original_WCValListBase_CGameThread_DestroyLink, WCValListBase_CGameThread_DestroyLink);
S3RE_HOOK(0x005b8760, DirectX_CGameApp_DeletingDestructor, decltype(&DirectX_CGameApp_DeletingDestructor), Original_DirectX_CGameApp_DeletingDestructor,
          DirectX_CGameApp_DeletingDestructor);
S3RE_HOOK(0x005b8830, DirectX_CGameAppDraw_DeletingDestructor, decltype(&DirectX_CGameAppDraw_DeletingDestructor),
          Original_DirectX_CGameAppDraw_DeletingDestructor, DirectX_CGameAppDraw_DeletingDestructor);
S3RE_HOOK(0x005b9100, DirectX_CApplication_DeletingDestructor, AppDeletingFn,
          Original_DirectX_CApplication_DeletingDestructor, DirectX_CApplication_DeletingDestructor);
S3RE_HOOK(0x00610210, Win32_CMessagedThread_DeletingDestructor, AppDeletingFn,
          Original_Win32_CMessagedThread_DeletingDestructor, Win32_CMessagedThread_DeletingDestructor);
S3RE_HOOK(0x006102b0, Win32_CWindowedApp_DeletingDestructor, AppDeletingFn,
          Original_Win32_CWindowedApp_DeletingDestructor, Win32_CWindowedApp_DeletingDestructor);
S3RE_HOOK(0x006101a0, Win32_CApplication_DeletingDestructor, AppDeletingFn,
          Original_Win32_CApplication_DeletingDestructor, Win32_CApplication_DeletingDestructor);

// Purpose: destructor of the game application: deletes every game thread
// still in its list, then the windowed-application part.
std::uint32_t __fastcall DirectX_CGameApp_Destructor(void* self, void* /*edx*/) {
    std::uint8_t* const object = Bytes(self) - 0x44;
    std::uint8_t* const vbptr = object + 4;
    Store(object, vtables::kCGameApp);
    StoreVirtualBaseVtables(vbptr, {vtables::kCGameApp_thread, vtables::kCGameApp_handle, vtables::kCGameApp_queue});
    Store(object + Entry(vbptr, 1), static_cast<std::uint32_t>(Entry(vbptr, 1) - 0x3c));
    Store(object + Entry(vbptr, 2), static_cast<std::uint32_t>(Entry(vbptr, 2) - 0x68));
    DestroyThreadBag(object + 0x20, /*ediIsList=*/true);
    return S3RE_CALL_AS(kWindowedAppDestroy, Win32_CWindowedApp_Destructor, ThisFn)(object + 0x24, nullptr);
}

// Purpose: destructor of the game application's thread list: deletes the
// threads still in it.
std::uint32_t __fastcall Win32_CWin32WaitableBag_CGameThread_Destructor(void* self, void* /*edx*/) {
    return DestroyThreadBag(Bytes(self), /*ediIsList=*/false);
}

// Purpose: destructor of a bag of waitables (the menu's network thread
// waits on one): deletes the waitables still in it.
std::uint32_t __fastcall Win32_CWin32WaitableBag_Waitable_Destructor(void* self, void* /*edx*/) {
    return DestroyThreadBag(Bytes(self), /*ediIsList=*/false, kWaitableBagVtables);
}

// Purpose: destructor of the drawing game application (then the game
// application's).
std::uint32_t __fastcall DirectX_CGameAppDraw_Destructor(void* self, void* /*edx*/) {
    std::uint8_t* const object = Bytes(self) - 0x4c;
    std::uint8_t* const vbptr = object + 4;
    Store(object, vtables::kCGameAppDraw);
    StoreVirtualBaseVtables(vbptr, {vtables::kCGameAppDraw_thread, vtables::kCGameAppDraw_handle,
                                    vtables::kCGameAppDraw_queue});
    Store(object + Entry(vbptr, 1), static_cast<std::uint32_t>(Entry(vbptr, 1) - 0x44));
    Store(object + Entry(vbptr, 2), static_cast<std::uint32_t>(Entry(vbptr, 2) - 0x70));
    return S3RE_CALL_AS(kGameAppDestroy, DirectX_CGameApp_Destructor, ThisFn)(object + 0x44, nullptr);
}

// Purpose: destructor of a thread with a message queue (deletes its
// "started" event).
std::uint32_t __fastcall Win32_CMessagedThread_Destructor(void* self, void* /*edx*/) {
    std::uint8_t* const object = Bytes(self) - 0x10;
    std::uint8_t* const vbptr = object;
    StoreVirtualBaseVtables(vbptr, {vtables::kCMessagedThread_thread, vtables::kCMessagedThread_handle,
                                    vtables::kCMessagedThread_queue});
    StoreVtordisp(vbptr, 1, 0xc);
    const std::int32_t lastEntry = Entry(vbptr, 1);  // (the original's EAX without an event)
    auto* const event = reinterpret_cast<std::uint8_t*>(static_cast<std::uintptr_t>(Load(object + 4)));
    if (event == nullptr) {
        return static_cast<std::uint32_t>(lastEntry);
    }
    const auto deleting = reinterpret_cast<Arg1Fn>(
        *reinterpret_cast<void* const*>(static_cast<std::uintptr_t>(Load(event + 4))));
    return deleting(event + 4, nullptr, 1);
}

// Purpose: destructor of a windowed application (its messaged-thread and
// application parts).
std::uint32_t __fastcall Win32_CWindowedApp_Destructor(void* self, void* /*edx*/) {
    std::uint8_t* const object = Bytes(self) - 0x24;
    std::uint8_t* const vbptr = object + 4;
    Store(object, vtables::kCWindowedApp);
    StoreVirtualBaseVtables(vbptr, {vtables::kCWindowedApp_thread, vtables::kCWindowedApp_handle,
                                    vtables::kCWindowedApp_queue});
    Store(object + Entry(vbptr, 1), static_cast<std::uint32_t>(Entry(vbptr, 1) - 0x1c));
    Store(object + Entry(vbptr, 2), static_cast<std::uint32_t>(Entry(vbptr, 2) - 0x48));
    // (the compiler's null check of the CMessagedThread base at +0xc)
    std::uint8_t* const messaged = object != nullptr ? object + 0xc : nullptr;
    S3RE_CALL_AS(kMessagedThreadDestroy, Win32_CMessagedThread_Destructor, ThisFn)(messaged + 0x10, nullptr);
    return S3RE_CALL_AS(kApplicationDestroy, Win32_CApplication_Destroy, ThisFn)(object + 0x14, nullptr);
}

// Purpose: frees a link of the game-thread list (the list's own
// deallocator if it has one).
std::uint32_t __fastcall WCValListBase_CGameThread_DestroyLink(void* self, void* /*edx*/, void* link) {
    if (link == nullptr) {
        return 0;  // the original leaves the caller's EAX (ignored)
    }
    S3RE_CALL_FOLDED_RET(ThisFn)(link, nullptr);
    using DeallocatorFn = std::uint32_t(__fastcall*)(void* link, std::uint32_t size);
    const auto deallocator = reinterpret_cast<DeallocatorFn>(static_cast<std::uintptr_t>(Load(Bytes(self) + 0x14)));
    if (deallocator != nullptr) {
        return deallocator(link, kLinkBytes);
    }
    using DeleteFn = std::uint32_t(__cdecl*)(void* block);
    return S3RE_CALL_AS(0x0061e4ef, msvc6::Crt_OperatorDelete,
                        DeleteFn)(link);  // the game's operator delete (EAX: its)
}

// Purpose: deleting destructor of the game application.
std::uintptr_t __fastcall DirectX_CGameApp_DeletingDestructor(s3re::game::framework::GameAppView* self, void* /*edx*/, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(self, flags, 0x44, kGameAppDestroy, 0x6c);
}

// Purpose: deleting destructor of the drawing game application.
std::uintptr_t __fastcall DirectX_CGameAppDraw_DeletingDestructor(s3re::game::framework::GameAppView* self, void* /*edx*/, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(self, flags, 0x4c, kGameAppDrawDestroy, 0x74);
}

// Purpose: deleting destructor of the DirectX application.
std::uintptr_t __fastcall DirectX_CApplication_DeletingDestructor(void* self, void* /*edx*/, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(self, flags, 0x28, kDirectXApplicationDestroy, 0x50);
}

// Purpose: deleting destructor of a thread with a message queue.
std::uintptr_t __fastcall Win32_CMessagedThread_DeletingDestructor(void* self, void* /*edx*/, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(self, flags, 0x10, kMessagedThreadDestroy, 0x34);
}

// Purpose: deleting destructor of a windowed application.
std::uintptr_t __fastcall Win32_CWindowedApp_DeletingDestructor(void* self, void* /*edx*/, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(self, flags, 0x24, kWindowedAppDestroy, 0x4c);
}

// Purpose: deleting destructor of the Win32 application.
std::uintptr_t __fastcall Win32_CApplication_DeletingDestructor(void* self, void* /*edx*/, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(self, flags, 0x14, kApplicationDestroy, 0);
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
    S3RE_CALL_AS(0x00621b7e, msvc6::HostCrt_Free, void(__cdecl*)(void*))(block);
}

struct Functions {
    AppDestroyFn gameApp, bag, gameAppDraw, messaged, windowedApp, waitableBag;
    DestroyLinkFn destroyLink;
    AppDeletingFn deleting[6];
};

Functions Originals() {
    return {Original_DirectX_CGameApp_Destructor,
            Original_Win32_CWin32WaitableBag_CGameThread_Destructor,
            Original_DirectX_CGameAppDraw_Destructor,
            Original_Win32_CMessagedThread_Destructor,
            Original_Win32_CWindowedApp_Destructor,
            Original_Win32_CWin32WaitableBag_Waitable_Destructor,
            Original_WCValListBase_CGameThread_DestroyLink,
            {test::AnyFunction(Original_DirectX_CGameApp_DeletingDestructor), test::AnyFunction(Original_DirectX_CGameAppDraw_DeletingDestructor),
             Original_DirectX_CApplication_DeletingDestructor, Original_Win32_CMessagedThread_DeletingDestructor,
             Original_Win32_CWindowedApp_DeletingDestructor, Original_Win32_CApplication_DeletingDestructor}};
}

Functions Ours() {
    return {&DirectX_CGameApp_Destructor,
            &Win32_CWin32WaitableBag_CGameThread_Destructor,
            &DirectX_CGameAppDraw_Destructor,
            &Win32_CMessagedThread_Destructor,
            &Win32_CWindowedApp_Destructor,
            &Win32_CWin32WaitableBag_Waitable_Destructor,
            &WCValListBase_CGameThread_DestroyLink,
            {test::AnyFunction(&DirectX_CGameApp_DeletingDestructor), test::AnyFunction(&DirectX_CGameAppDraw_DeletingDestructor),
             &DirectX_CApplication_DeletingDestructor, &Win32_CMessagedThread_DeletingDestructor,
             &Win32_CWindowedApp_DeletingDestructor, &Win32_CApplication_DeletingDestructor}};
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

bool CompareDestroyLink(test::Context& ctx, DestroyLinkFn ours, int cases) {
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
            const std::uint32_t eax = (run == 0 ? Original_WCValListBase_CGameThread_DestroyLink : ours)(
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
    const std::uint32_t r = Win32_CMessagedThread_Destructor(self, edx);
    StoreVtordisp(Bytes(self) - 0x10, 1, 0x10);  // wrong: the vtordisp distance
    return r;
}

std::uintptr_t __fastcall WrongDeleting(void* self, void* /*edx*/, std::uint32_t flags) {
    return VirtualBaseDeletingDestructor(self, flags, 0x44, kGameAppDestroy, 0x68);  // wrong queue part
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

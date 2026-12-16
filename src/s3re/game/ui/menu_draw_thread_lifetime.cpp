// Constructor and destructor of the menu thread Menus::CDrawThread
// (Dirk\netdialogs.cpp; wip/netdialogs-r16). Layout: menus_layout.h.
//
// Menus::CDrawThread::CDrawThread (0x00492f50; thiscall (eventQueue, a2,
//   a3, startInSetup (byte), menuState, mostDerived) ret 0x18): the most
//   derived object first gets its vbtable (+0x58, 0x6584ec) and its virtual
//   base CScreenElement (0x415610 on +0x150); then
//   DirectX::CGameDrawThread::CGameDrawThread (0x5b6530) on the object and
//   CScreen::CScreen (0x417d10, not most derived) on +0x54; the arguments
//   stored (+0xe8, +0xec, +0xf0, +0x110, +0x104), +0xf4 / +0xfc / +0x100
//   cleared; the waitable bag at +0x114 built inline (Win32::CObject
//   0x610320, its list's +8..+0x18 cleared, the WCPtrSList vtable 0x657344,
//   the bag's vtable, the list's final vtable, growth 127 at +0x11c); +0x130,
//   +0x134, +0x13c, +0x140, +0x148 cleared, +0x144 = g_campaignMission - 1;
//   then the class's vtables (+0, +4, +0x54, the virtual base's through the
//   vbptr at +0x58 with its vtordisp d - 0xf8); +0x29 = 1; the timer: new
//   Win32::CTimer(0) (0x30 bytes, 0x60cc70; 0 when operator new fails) at
//   +0xfc, Win32::ThrowOutOfMemory (0x610960: "lpTimer", the file, line 5052) when
//   there is none; with startInSetup the menu state is 3. EAX = this.
//   When a step throws, the original's unwinding destroys the parts built
//   so far; ours doesn't model that (nothing here throws in the game but
//   the out-of-memory error).
// Menus::CDrawThread::~CDrawThread (0x00493140; ECX = the handle part, +4;
//   offsets below from the object): the vtables restored as above; the
//   timer (+0xfc) deleted (its +4 part's slot 0 with 1) when set; the waitable bag at
//   +0x114 destroyed inline as ~CLogicThread's (while its list has
//   entries: get(0) 0x60b500, the list's slot 1 with the link and the
//   waitable's deleting destructor (its +4 part, slot 0 with 1);
//   clearAndDestroy 0x60b560; the list's base vtables 0x657430 (entries
//   left: the hook 0x59f200 and clearAndDestroy) and 0x657424 with
//   ~WCIsvListBase 0x60b5a0; ~CObject 0x610330 on the bag); then the
//   CScreen part's (+0x54) message list at +0x7c (vtables 0x656a4c /
//   0x656a40 the same way) and its CScreenGroup ~CScreenGroup 0x416da0 on
//   +0x80 (the part's address null-checked by the compiler); then
//   ~CGameDrawThread 0x5b65a0 on the handle part. EAX = its.

#include "game/framework/thread_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/menus_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void* __cdecl Crt_OperatorNew(std::uint32_t size);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
struct IsvSList;
struct SLink;
// watcom/isv_slist.cpp
SLink* __fastcall WCIsvSListBase_Get(IsvSList* self, void*, std::int32_t index);
std::uint32_t __fastcall WCIsvSListBase_ClearAndDestroy(IsvSList* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/directx_draw_thread.cpp
std::uint32_t __fastcall DirectX_CGameDrawThread_Destroy(void* handle, void*);
// framework/framework_small.cpp
std::uint32_t __fastcall WCIsvListBase_Destroy(void* self, void*);
// framework/win32_classes.cpp
void __fastcall Win32_CObject_Destroy(void* self, void*);
void* __fastcall Win32_CObject_Construct(void* self, void*);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// framework/win32_timer.cpp
game::framework::CTimer* __fastcall Win32_CTimer_Construct(game::framework::CTimer* self, void*,
                                                           std::uint32_t resolution);
// ui/controls.cpp
std::uintptr_t __fastcall CScreen_Construct(std::uintptr_t self, void*, std::uint32_t mostDerived);
// ui/screen_element.cpp
// ui/ui_group_members.cpp
std::uint32_t __fastcall CScreenGroup_Destroy(std::uintptr_t self, void*);

namespace {

using menus::CDrawThread;

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);

constexpr std::uintptr_t kScreenConstruct = 0x00417d10;      // CScreen::CScreen (ours)
constexpr std::uintptr_t kObjectConstruct = 0x00610320;      // Win32::CObject::CObject (ours)
constexpr std::uintptr_t kTimerConstruct = 0x0060cc70;       // Win32::CTimer::CTimer (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;     // Win32::ThrowOutOfMemory (ours)
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;          // operator new
constexpr std::uintptr_t kListGet = 0x0060b500;              // WCIsvSListBase::get(index)
constexpr std::uintptr_t kListClearAndDestroy = 0x0060b560;  // WCIsvSListBase::clearAndDestroy
constexpr std::uintptr_t kContainerHook = 0x0059f200;        // the containers' exception hook (`ret`)
constexpr std::uintptr_t kIsvListBaseDestroy = 0x0060b5a0;   // WCIsvListBase::~WCIsvListBase (ours)
constexpr std::uintptr_t kObjectDestroy = 0x00610330;        // Win32::CObject::~CObject (ours)
constexpr std::uintptr_t kScreenGroupDestroy = 0x00416da0;   // CScreenGroup::~CScreenGroup (ours)
constexpr std::uintptr_t kGameDrawThreadDestroy = 0x005b65a0;  // DirectX::CGameDrawThread::~ (ours)

constexpr std::uint32_t kHandlePart = 4;     // the destructor's `this`, from the object
constexpr std::uint32_t kScreenVbPtr = 0x58;
constexpr std::uint32_t kElementPart = 0x150;
constexpr std::uint32_t kListGrowth = 127;
constexpr std::uint32_t kTimerBytes = 0x30;
constexpr std::uint32_t kLineTimer = 5052;       // Dirk\netdialogs.cpp
constexpr std::uint32_t kStateSetup = 3;         // start in the game setup (startInSetup)
constexpr int kListSlotDestroyLink = 1;
constexpr int kDeletingSlot = 0;

template <typename F>
std::uint32_t Call0(F function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}
template <typename F>
std::uint32_t Call1(F function, std::uintptr_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(function)(self, nullptr, a);
}

std::uint32_t CallVirtual1(std::uintptr_t object, int slot, std::uint32_t a) {
    const auto* vtable = reinterpret_cast<const std::uintptr_t*>(static_cast<std::uintptr_t>(*reinterpret_cast<const std::uint32_t*>(object)));
    return reinterpret_cast<Member1>(vtable[slot])(object, nullptr, a);
}

// The class's vtables (also the virtual base's through the vbptr at +0x58,
// with its vtordisp).
void StoreVtables(CDrawThread* self) {
    self->waitable.vtable = vtables::kMenusCDrawThread;
    self->waitable.handle.vtable = vtables::kMenusCDrawThread_handle;
    self->screen.vtable = vtables::kMenusCDrawThread_screen;
    ui::CScreenElement* const element = self->screen.Element();
    element->vtable = vtables::kMenusCDrawThread_element;
    reinterpret_cast<std::int32_t*>(element)[-1] =
        self->screen.vbptr[1] - static_cast<std::int32_t>(kElementPart - kScreenVbPtr);
}

// A Watcom list base's destructor as the compiler inlines it: the value
// list's vtable (entries left: the hook and clearAndDestroy), then the
// intrusive list's vtable and ~WCIsvListBase.
template <typename List>
void DestroyListBases(List* list, std::uint32_t valueVtable, std::uint32_t isvVtable) {
    const auto address = reinterpret_cast<std::uintptr_t>(list);
    list->vtable = valueVtable;
    if (list->last != nullptr) {
        Call0(S3RE_CALL(kContainerHook, NoOp), address);
        Call0(S3RE_CALL(kListClearAndDestroy, watcom::WCIsvSListBase_ClearAndDestroy), address);
    }
    list->vtable = isvVtable;
    Call0(S3RE_CALL(kIsvListBaseDestroy, WCIsvListBase_Destroy), address);
}

// ~CWin32WaitableBag: deletes the objects the thread waited for.
void DestroyWaitableBag(framework::CWaitableBag* bag) {
    framework::PtrSList* const list = &bag->waitables;
    const auto listAddress = reinterpret_cast<std::uintptr_t>(list);
    bag->vtable = vtables::kCWin32WaitableBag;
    list->vtable = vtables::kWaitablePtrSList;
    while (list->last != nullptr) {
        const auto* const link = reinterpret_cast<const watcom::SLink*>(static_cast<std::uintptr_t>(
            Call1(S3RE_CALL(kListGet, watcom::WCIsvSListBase_Get), listAddress, 0)));
        if (link == nullptr) {
            continue;
        }
        auto* const waitable = reinterpret_cast<framework::CWaitable*>(static_cast<std::uintptr_t>(link->data));
        CallVirtual1(listAddress, kListSlotDestroyLink,
                     static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(link)));
        if (waitable != nullptr) {
            CallVirtual1(reinterpret_cast<std::uintptr_t>(&waitable->handle), kDeletingSlot, 1);
        }
    }
    Call0(S3RE_CALL(kListClearAndDestroy, watcom::WCIsvSListBase_ClearAndDestroy), listAddress);
    DestroyListBases(list, vtables::kWaitableValListBase, vtables::kWaitableIsvSListBase);
    Call0(S3RE_CALL(kObjectDestroy, Win32_CObject_Destroy), reinterpret_cast<std::uintptr_t>(bag));
}

}  // namespace

// Purpose: Builds the menu thread (the thread that runs the menus and their
// dialogs) with its timer.
std::uint32_t __fastcall MenusDrawThread_Construct(CDrawThread* self, void*, std::uint32_t eventQueue,
                                                   std::uint32_t a2, std::uint32_t a3, std::uint32_t startInSetup,
                                                   std::uint32_t menuState, std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        self->screen.vbptr = reinterpret_cast<const std::int32_t*>(
            static_cast<std::uintptr_t>(static_cast<std::uint32_t>(vtables::kMenusCDrawThread_vbtable)));
        self->element.Construct();
    }
    static_cast<framework::CGameDrawThread*>(self)->Construct();
    Call1(S3RE_CALL(kScreenConstruct, CScreen_Construct), reinterpret_cast<std::uintptr_t>(&self->screen), 0);
    self->unk0ec = a2;
    self->event_queue = eventQueue;
    self->unk110 = static_cast<std::uint8_t>(startInSetup);
    self->shared = reinterpret_cast<MenuSharedData*>(static_cast<std::uintptr_t>(a3));
    self->graphics = nullptr;
    self->timer = 0;
    self->current_screen = nullptr;
    self->menuState = menuState;
    framework::CWaitableBag& waits = self->waits;
    Call0(S3RE_CALL(kObjectConstruct, Win32_CObject_Construct), reinterpret_cast<std::uintptr_t>(&waits));
    waits.waitables = {};  // (the base's vtable first, then the list's own)
    waits.vtable = vtables::kCWin32WaitableBag;
    waits.waitables.vtable = vtables::kWaitablePtrSList;
    waits.waitables.unk04 = kListGrowth;
    self->message_box = nullptr;
    self->unk134 = 0;
    self->modal_depth = 0;
    self->exiting = 0;
    self->unk148 = 0;
    self->unk144 = g_campaignMission.get() - 1;
    StoreVtables(self);
    self->wait_inactive = 1;
    std::uint32_t timer = reinterpret_cast<std::uint32_t>(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(kTimerBytes));
    if (timer != 0) {
        timer = Call1(S3RE_CALL(kTimerConstruct, Win32_CTimer_Construct), timer, 0);
    }
    self->timer = timer;
    if (timer == 0) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpTimer.c_str(), texts::kNetdialogsFile.c_str(),
                                                             kLineTimer);
    }
    if (self->unk110 != 0) {
        self->menuState = kStateSetup;
    }
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self));
}

// Purpose: Destroys the menu thread: its timer, the list of objects
// it waits for and its screen's parts, then the game draw thread.
std::uint32_t __fastcall MenusDrawThread_Destroy(std::uintptr_t handlePart, void*) {
    auto* const self = reinterpret_cast<CDrawThread*>(handlePart - kHandlePart);
    StoreVtables(self);
    if (const std::uint32_t timer = self->timer; timer != 0) {
        CallVirtual1(timer + kHandlePart, kDeletingSlot, 1);
    }
    DestroyWaitableBag(&self->waits);
    DestroyListBases(&self->screen.messages, vtables::kWCValListBase_MsgConsole, vtables::kWCIsvSListBase_MsgConsole);
    // (its `this` is where the element of a plain CScreenGroup would be)
    Call0(S3RE_CALL(kScreenGroupDestroy, CScreenGroup_Destroy),
          reinterpret_cast<std::uintptr_t>(&self->screen) + offsetof(ui::WithElement<ui::CScreenGroup>, own_element));
    return Call0(S3RE_CALL(kGameDrawThreadDestroy, DirectX_CGameDrawThread_Destroy), handlePart);
}

using ConstructFn = std::uint32_t(__fastcall*)(CDrawThread* self, void* edx, std::uint32_t eventQueue,
                                               std::uint32_t a2, std::uint32_t a3, std::uint32_t startInSetup,
                                               std::uint32_t menuState, std::uint32_t mostDerived);
S3RE_HOOK(0x00492f50, MenusDrawThread_Construct, ConstructFn, Original_MenusDrawThread_Construct,
          MenusDrawThread_Construct);
S3RE_HOOK(0x00493140, MenusDrawThread_Destroy, Member0, Original_MenusDrawThread_Destroy, MenusDrawThread_Destroy);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the thread object at kObject in a
// random buffer, its vbptr (+0x58) leading to a vbtable with displacement
// 0xf8; every callee a recording stub. The constructor: random arguments,
// operator new giving a block in the buffer or 0 (by a byte of the
// buffer), g_campaignMission random (restored). The destructor: the timer
// (+0xfc) an object or 0, the bag's list with 0..3 entries; get(0) hands out
// links in the buffer (or 0) and counts the list down, the list's slot 1
// (base_destroy_link 0x5b7ff0, reached through the game's vtable) a stub.
// Compared: EAX, the calls, the buffer.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kBag = 0x114;        // Win32::CWin32WaitableBag (its list at +4)

constexpr std::uint32_t kScreenGroup = 0x80;     // the CScreen part's CScreenGroup

constexpr std::uint32_t kScreenMessages = 0x7c;  // the CScreen part's message list

constexpr std::uint32_t kBagList = kBag + 4;

constexpr std::uint32_t kScreenPart = 0x54;  // the CScreen part

constexpr std::uintptr_t kGameDrawThreadConstruct = 0x005b6530;  // DirectX::CGameDrawThread::CGameDrawThread (ours)

constexpr std::uintptr_t kElementConstruct = 0x00415610;     // CScreenElement::CScreenElement (ours)

std::uint32_t& Dword(std::uintptr_t address) {
    return *reinterpret_cast<std::uint32_t*>(address);
}

namespace kit = ui::kit;

constexpr std::size_t kObject = 0x1000;
constexpr std::size_t kOwned = 0x2000;      // +4: a fake vtable
constexpr std::size_t kLinks = 0x2100;      // links of 8 bytes
constexpr std::size_t kWaitables = 0x2200;  // waitables (+4: a fake vtable)
constexpr std::size_t kTimerBlock = 0x2400;
constexpr std::size_t kNewFails = 0x2600;   // a byte: operator new fails
constexpr std::uintptr_t kDestroyLink = 0x005b7ff0;  // WCValListBase::base_destroy_link (the list's slot 1)

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    std::uint8_t* const b = reinterpret_cast<std::uint8_t*>(kit::Current().base);
    if (call.callee == kOperatorNew) {
        return b[kNewFails] % 4 == 0 ? 0 : static_cast<std::uint32_t>(kit::Current().base + kTimerBlock);
    }
    if (call.callee == kListGet) {
        std::uint32_t& count = Dword(kit::Current().base + kObject + kBagList + 8);
        const std::uint32_t n = count--;
        return n % 3 == 0 ? 0 : static_cast<std::uint32_t>(kit::Current().base + kLinks + 8 * (n % 4));
    }
    (void)raw;
    return call.callee ^ call.self ^ (call.args[0] * 31);
}

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::VbPtr(b, kObject + kScreenVbPtr, 0xf8, 0);
    if (r.Chance(1, 4)) {
        kit::Put(b, kObject + 0xfc, 0);
    } else {
        kit::Link(b, kObject + 0xfc, kOwned);
    }
    kit::FakeObject(b, kOwned + 4);
    for (std::size_t k = 0; k < 4; ++k) {
        const std::size_t waitable = kWaitables + 0x10 * k;
        kit::FakeObject(b, waitable + 4);
        if (k == 2) {
            kit::Put(b, kLinks + 8 * k + 4, 0);
        } else {
            kit::Link(b, kLinks + 8 * k + 4, waitable);
        }
    }
    kit::Put(b, kObject + kBagList + 8, r.Below(4));
    // The CScreen part's message list: entries or none.
    kit::Put(b, kObject + kScreenPart + kScreenMessages + 8, r.Chance(1, 2) ? 0 : r.Next32());
}

struct Functions {
    ConstructFn construct = &MenusDrawThread_Construct;
    Member0 destroy = &MenusDrawThread_Destroy;
};

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    kit::Stubs stubs;
    stubs.This<kElementConstruct, 0>()
        .This<kGameDrawThreadConstruct, 0>()
        .This<kScreenConstruct, 1>()
        .This<kObjectConstruct, 0>()
        .This<kTimerConstruct, 1>()
        .Fast<kThrowOutOfMemory, 1>()
        .Cdecl<kOperatorNew, 1>()
        .This<kListGet, 1>()
        .This<kListClearAndDestroy, 0>()
        .This<kContainerHook, 0>()
        .This<kIsvListBaseDestroy, 0>()
        .This<kObjectDestroy, 0>()
        .This<kScreenGroupDestroy, 0>()
        .This<kGameDrawThreadDestroy, 0>()
        .This<kDestroyLink, 1>();
    const std::int32_t savedMission = g_campaignMission.get();
    const auto construct = [](ConstructFn fn, std::uintptr_t base, test::Rng& r) {
        reinterpret_cast<std::uint8_t*>(base)[kNewFails] = static_cast<std::uint8_t>(r.Next32());
        g_campaignMission.get() = static_cast<std::int32_t>(r.Range(-1, 80));
        const std::uint32_t queue = r.Next32();
        const std::uint32_t a2 = r.Next32();
        const std::uint32_t a3 = r.Next32();
        const std::uint32_t setup = r.Chance(1, 2) ? 0 : r.Next32();
        const std::uint32_t state = r.Below(24);
        const std::uint32_t mostDerived = r.Chance(1, 2) ? 0 : 1;
        return fn(reinterpret_cast<CDrawThread*>(base + kObject), nullptr, queue, a2, a3, setup, state, mostDerived);
    };
    kit::Compare(
        ctx, "CDrawThread()", cases, Setup,
        [&](std::uintptr_t base, test::Rng& r) { return construct(Original_MenusDrawThread_Construct, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return construct(f.construct, base, r); }, 0xffffffffu, &Effect);
    kit::Compare(
        ctx, "~CDrawThread", cases, Setup,
        [&](std::uintptr_t base, test::Rng&) {
            return Original_MenusDrawThread_Destroy(base + kObject + kHandlePart, nullptr);
        },
        [&](std::uintptr_t base, test::Rng&) { return f.destroy(base + kObject + kHandlePart, nullptr); },
        0xffffffffu, &Effect);
    g_campaignMission.get() = savedMission;
}

// Wrong: the mission stored as it is.
std::uint32_t __fastcall WrongConstruct(CDrawThread* self, void* edx, std::uint32_t eventQueue, std::uint32_t a2,
                                        std::uint32_t a3, std::uint32_t startInSetup, std::uint32_t menuState,
                                        std::uint32_t mostDerived) {
    const std::uint32_t result =
        MenusDrawThread_Construct(self, edx, eventQueue, a2, a3, startInSetup, menuState, mostDerived);
    self->unk144 = g_campaignMission.get();
    return result;
}
// Wrong: the waitables kept.
std::uint32_t __fastcall WrongDestroy(std::uintptr_t handlePart, void*) {
    const std::uintptr_t object = handlePart - kHandlePart;
    auto* const self = reinterpret_cast<CDrawThread*>(object);
    StoreVtables(self);
    if (const std::uint32_t owned = reinterpret_cast<CDrawThread*>(object)->timer; owned != 0) {
        CallVirtual1(owned + 4, kDeletingSlot, 1);
    }
    Dword(object + kBagList + 8) = 0;
    DestroyWaitableBag(&self->waits);
    const std::uintptr_t screen = object + kScreenPart;
    DestroyListBases(&self->screen.messages, vtables::kWCValListBase_MsgConsole, vtables::kWCIsvSListBase_MsgConsole);
    Call0(kScreenGroupDestroy, screen + kScreenGroup);
    return Call0(kGameDrawThreadDestroy, handlePart);
}

}  // namespace

S3RE_TEST(MenusDrawThreadLifetime_MatchOriginal) {
    CompareAll(ctx, Functions{}, 300);
}

S3RE_TEST(MenusDrawThreadLifetime_ComparisonDetectsWrongImplementation) {
    Functions a;
    a.construct = &WrongConstruct;
    Functions b;
    b.destroy = &WrongDestroy;
    for (const Functions& wrong : {a, b}) {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 100);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

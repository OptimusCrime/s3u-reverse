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
#include "game/framework/waitable_bag.h"
#include "game/call.h"
#include "game/framework/game_new.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/menus_layout.h"
#include "game/vtables.h"
#include "msvc6/virtual_class.h"
#include "hooks.h"
#include "watcom/slist_test_stubs.h"
#include "test/difftest.h"
#include "game/framework/thread_test_parts.h"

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
// framework/framework_small.cpp
void __fastcall WCIsvListBase_Destroy(s3re::watcom::IsvSList* self, void*);
// framework/win32_classes.cpp
void __fastcall Win32_CObject_Destroy(s3re::game::framework::CObject* self, void*);
s3re::game::framework::CObject* __fastcall Win32_CObject_Construct(s3re::game::framework::CObject* self, void*);
// framework/win32_errors.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// framework/win32_timer.cpp
game::framework::CTimer* __fastcall Win32_CTimer_Construct(game::framework::CTimer* self, void*,
                                                           std::uint32_t resolution);
// ui/screen_element.cpp
// ui/ui_group_members.cpp

namespace {

using menus::CDrawThread;

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);

constexpr std::uintptr_t kTimerConstruct = 0x0060cc70;       // Win32::CTimer::CTimer (ours)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;     // Win32::ThrowOutOfMemory (ours)
constexpr std::uintptr_t kOperatorNew = 0x0061efb9;          // operator new

constexpr std::uint32_t kHandlePart = 4;     // the destructor's `this`, from the object
constexpr std::uint32_t kScreenVbPtr = 0x58;
constexpr std::uint32_t kTimerBytes = sizeof(framework::CTimer);  // 0x30
constexpr std::uint32_t kLineTimer = 5052;       // Dirk\netdialogs.cpp
constexpr std::uint32_t kStateSetup = 3;         // start in the game setup (startInSetup)

}  // namespace

// The complete object also constructs the CScreen's virtual base. Everything
// is destroyed again when the timer can't be made.
menus::CDrawThread::CDrawThread(MessageQueue* eventQueue, framework::CDirectDraw* directDraw,
                                MenuSharedData* sharedData, std::uint32_t startInSetup, std::uint32_t firstState)
    : ui::CScreenElement(S3RE_ORIGINAL_VBTABLE(this, kScreenVbPtr, kMenusCDrawThread)),
      event_queue(eventQueue),
      direct_draw(directDraw),
      shared(sharedData),
      graphics(nullptr),
      timer(nullptr),
      current_screen(nullptr),
      menuState(firstState),
      unk110(static_cast<std::uint8_t>(startInSetup)),
      message_box(nullptr),
      unk134(0),
      modal_depth(0),
      exiting(0),
      unk144(g_campaignMission.get() - 1),
      unk148(0) {
    S3RE_PART_FUNCTION(MenusDrawThread_ConstructPart, 32);
    S3RE_ORIGINAL_VTABLE(this, kMenusCDrawThread);
    S3RE_ORIGINAL_VTABLE(static_cast<framework::CWin32Handle*>(this), kMenusCDrawThread_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<ui::CScreen*>(this), kMenusCDrawThread_screen);
    S3RE_ORIGINAL_VTABLE(static_cast<ui::CScreenElement*>(this), kMenusCDrawThread_element);
    wait_inactive = 1;
    timer = framework::AllocateObject<framework::CTimer>(kTimerBytes);
    if (timer != nullptr) {
        timer = S3RE_CALL(kTimerConstruct, Win32_CTimer_Construct)(timer, nullptr, 0);
    }
    if (timer == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kLpTimer.c_str(), texts::kNetdialogsFile.c_str(),
                                                             kLineTimer);
    }
    if (unk110 != 0) {
        menuState = kStateSetup;
    }
}

// Then the list of objects it waits for, its screen's parts and the game
// draw thread; the virtual base only with the complete object.
menus::CDrawThread::~CDrawThread() noexcept(false) {
    S3RE_PART_FUNCTION(MenusDrawThread_DestroyPart, 4);
    S3RE_ORIGINAL_VTABLE(this, kMenusCDrawThread);
    S3RE_ORIGINAL_VTABLE(static_cast<framework::CWin32Handle*>(this), kMenusCDrawThread_handle);
    S3RE_ORIGINAL_VTABLE(static_cast<ui::CScreen*>(this), kMenusCDrawThread_screen);
    S3RE_ORIGINAL_VTABLE(static_cast<ui::CScreenElement*>(this), kMenusCDrawThread_element);
    delete timer;
}

// The two under their second names (S3RE_PART_FUNCTION): the constructor with
// its hidden last argument, the destructor of the own part.
extern "C" {
CDrawThread* __fastcall MenusDrawThread_ConstructPart(CDrawThread* self, S3RE_PART_EDX(void* edx) MessageQueue* eventQueue,
                                                      framework::CDirectDraw* directDraw, MenuSharedData* shared,
                                                      std::uint32_t startInSetup, std::uint32_t menuState,
                                                      std::uint32_t mostDerived) noexcept(false);
void __fastcall MenusDrawThread_DestroyPart(CDrawThread* self) noexcept(false);
}

// Purpose: Builds the menu thread (the thread that runs the menus and their
// dialogs) with its timer.
s3re::game::menus::CDrawThread* __fastcall MenusDrawThread_Construct(CDrawThread* self, void*, s3re::game::MessageQueue* eventQueue,
                                                   s3re::game::framework::CDirectDraw* a2, s3re::game::MenuSharedData* a3, std::uint32_t startInSetup,
                                                   std::uint32_t menuState, std::uint32_t mostDerived) {
    return MenusDrawThread_ConstructPart(self, S3RE_PART_EDX(nullptr) eventQueue, a2, a3, startInSetup, menuState, mostDerived);
}

// Purpose: Destroys the menu thread: its timer, the list of objects
// it waits for and its screen's parts, then the game draw thread.
void __fastcall MenusDrawThread_Destroy(s3re::game::framework::CWin32Handle* handlePart, void*) {
    MenusDrawThread_DestroyPart(framework::ObjectOfHandle<CDrawThread>(handlePart));
}

using ConstructFn = decltype(&MenusDrawThread_Construct);
S3RE_HOOK(0x00492f50, MenusDrawThread_Construct, ConstructFn, Original_MenusDrawThread_Construct,
          MenusDrawThread_Construct);
S3RE_HOOK(0x00493140, MenusDrawThread_Destroy, decltype(&MenusDrawThread_Destroy), Original_MenusDrawThread_Destroy, MenusDrawThread_Destroy);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the thread object at kObject in a
// random buffer, its vbptr (+0x58) leading to a vbtable with displacement
// 0xf8. The base classes' constructors and destructors run; the callees
// behind them (the event, the critical section, the timer, operator new, the
// lists' clearAndDestroy) are recording stubs. The constructor: random
// arguments, operator new giving a block in the buffer or 0 (by a byte of the
// buffer; the children vector always gets its block), g_campaignMission random
// (restored). The destructor: an empty screen, a thread that never ran; the timer
// (+0xfc) an object or 0, the bag's list with 0..3 entries; get(0) hands out
// links in the buffer (or 0) and counts the list down, the list's slot 1
// (base_destroy_link 0x5b7ff0, reached through the game's vtable) a stub.
// Compared: EAX (the constructor's), the calls, the buffer.
// ---------------------------------------------------------------------------

namespace {

template <typename F>
std::uint32_t Call0(F function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}

constexpr std::uintptr_t kIsvListBaseDestroy = 0x0060b5a0;   // WCIsvListBase::~WCIsvListBase (ours)
constexpr std::uintptr_t kContainerHook = 0x0059f200;        // the containers' exception hook (`ret`)
constexpr std::uintptr_t kListClearAndDestroy = 0x0060b560;  // WCIsvSListBase::clearAndDestroy
constexpr std::uintptr_t kListGet = 0x0060b500;              // WCIsvSListBase::get(index)
constexpr std::uint32_t kBag = 0x114;        // Win32::CWin32WaitableBag (its list at +4)
constexpr std::uint32_t kScreenMessages = 0x7c;  // the CScreen part's message list
constexpr std::uint32_t kBagList = kBag + 4;
constexpr std::uint32_t kScreenPart = 0x54;  // the CScreen part

std::uint32_t& Dword(std::uintptr_t address) {
    return *reinterpret_cast<std::uint32_t*>(address);
}

namespace kit = ui::kit;

constexpr std::size_t kObject = 0x1000;
constexpr std::size_t kOwned = 0x2000;      // +4: a fake vtable
constexpr std::size_t kLinks = 0x2100;      // links of 8 bytes
constexpr std::size_t kWaitables = 0x2200;  // waitables (+4: a fake vtable)
constexpr std::size_t kTimerBlock = 0x2400;
constexpr std::size_t kChildrenBlock = 0x2480;
constexpr std::uint32_t kChildrenBytes = 10 * 4;  // a group's children vector starts with room for 10
constexpr std::size_t kNewFails = 0x2600;   // a byte: operator new fails
constexpr std::uintptr_t kDestroyLink = 0x005b7ff0;  // WCValListBase::base_destroy_link (the list's slot 1)

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    std::uint8_t* const b = reinterpret_cast<std::uint8_t*>(kit::Current().base);
    if (call.callee == kOperatorNew) {
        if (raw[0] == kChildrenBytes) {
            return static_cast<std::uint32_t>(kit::Current().base + kChildrenBlock);
        }
        return b[kNewFails] % 4 == 0 ? 0 : static_cast<std::uint32_t>(kit::Current().base + kTimerBlock);
    }
    if (call.callee == kListGet) {
        std::uint32_t& count = Dword(kit::Current().base + kObject + kBagList + 8);
        const std::uint32_t n = count--;
        return n % 3 == 0 ? 0 : static_cast<std::uint32_t>(kit::Current().base + kLinks + 8 * (n % 4));
    }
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
    auto* const thread = reinterpret_cast<CDrawThread*>(b + kObject);
    framework::thread_parts::MakeEmpty(thread);
    // The CScreen part: no children and nothing on its three stacks.
    const std::size_t group = kObject + kScreenPart;
    for (const std::size_t vector : {0x0cu, 0x34u, 0x4cu, 0x64u}) {
        for (std::size_t at = 4; at < sizeof(watcom::WCStack<ui::CScreenElement*>); at += 4) {
            kit::Put(b, group + vector + at, 0);
        }
    }
    // Its message list: entries or none.
    kit::Put(b, kObject + kScreenPart + kScreenMessages + 8, r.Chance(1, 2) ? 0 : r.Next32());
}

std::uint32_t __fastcall ListBaseDestroyStub(std::uint32_t self, void*) {
    const std::uint32_t none[1] = {0};
    const std::uint32_t eax = kit::Record(static_cast<std::uint32_t>(kIsvListBaseDestroy), self, none, 0, false);
    watcom::LeaveDestroyedListBase(self);
    return eax;
}

struct Functions {
    ConstructFn construct = &MenusDrawThread_Construct;
    Member0 destroy = test::AnyFunction(&MenusDrawThread_Destroy);
};

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    kit::Stubs stubs;
    stubs.This<framework::thread_parts::kEventConstruct, 0>()
        .This<framework::thread_parts::kEventCreate, 4>()
        .This<framework::thread_parts::kSectionConstruct, 0>()
        .This<framework::thread_parts::kHandleClose, 0>()
        .This<kTimerConstruct, 1>()
        .Fast<kThrowOutOfMemory, 1>()
        .Cdecl<kOperatorNew, 1>()
        .This<kListGet, 1>()
        .This<kListClearAndDestroy, 0>()
        .This<kContainerHook, 0>()
        .This<kDestroyLink, 1>();
    test::ScopedJump listBaseDestroy(kIsvListBaseDestroy, reinterpret_cast<const void*>(&ListBaseDestroyStub));
    const std::int32_t savedMission = g_campaignMission.get();
    const auto construct = [](ConstructFn fn, std::uintptr_t base, test::Rng& r) {
        reinterpret_cast<std::uint8_t*>(base)[kNewFails] = static_cast<std::uint8_t>(r.Next32());
        g_campaignMission.get() = static_cast<std::int32_t>(r.Range(-1, 80));
        auto* const queue = reinterpret_cast<game::MessageQueue*>(r.Next32());
        auto* const a2 = reinterpret_cast<framework::CDirectDraw*>(r.Next32());
        MenuSharedData* const a3 = reinterpret_cast<game::MenuSharedData*>(r.Next32());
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
            return Original_MenusDrawThread_Destroy(test::AnyPointer(base + kObject + kHandlePart), nullptr);
        },
        [&](std::uintptr_t base, test::Rng&) { return f.destroy(base + kObject + kHandlePart, nullptr); },
        0, &Effect);  // (a destructor has no result)
    g_campaignMission.get() = savedMission;
}

// Wrong: the mission stored as it is.
menus::CDrawThread* __fastcall WrongConstruct(CDrawThread* self, void* edx, game::MessageQueue* eventQueue, framework::CDirectDraw* a2,
                                        s3re::game::MenuSharedData* a3, std::uint32_t startInSetup, std::uint32_t menuState,
                                        std::uint32_t mostDerived) {
    menus::CDrawThread* const result =
        MenusDrawThread_Construct(self, edx, eventQueue, a2, a3, startInSetup, menuState, mostDerived);
    self->unk144 = g_campaignMission.get();
    return result;
}
// Wrong: the waitables kept.
std::uint32_t __fastcall WrongDestroy(std::uintptr_t handlePart, void*) {
    const std::uintptr_t object = handlePart - kHandlePart;
    Dword(object + kBagList + 8) = 0;
    MenusDrawThread_Destroy(reinterpret_cast<framework::CWin32Handle*>(handlePart), nullptr);
    return 0;
}

}  // namespace

S3RE_TEST(MenusDrawThreadLifetime_MatchOriginal) {
    CompareAll(ctx, Functions{}, 300);
}

S3RE_TEST(MenusDrawThreadLifetime_ComparisonDetectsWrongImplementation) {
    Functions a;
    a.construct = test::AnyFunction(&WrongConstruct);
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

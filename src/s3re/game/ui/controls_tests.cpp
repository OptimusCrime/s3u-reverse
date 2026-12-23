// Tests of the controls' construction, destruction and timer ticks and of
// CScreen's message queue: control.cpp, button.cpp, image_button.cpp,
// animated_button.cpp, text_button.cpp, screen_group.cpp, screen.cpp,
// group_control.cpp and CStaticText's text-id constructor (ui_static_text.cpp),
// which call each other. The functions are described there.
//
// Each case runs the original and ours on the same random 0x2000-byte arena
// (set up alike before each run): objects in it, vbtable pointers to small
// tables in it whose displacement keeps the virtual base inside, the
// callees replaced by recording stubs (pointer arguments into the arena as
// offsets, rect arguments by their contents), virtual slot 0 calls through
// a fake vtable recorded too, timeGetTime from a fake clock. Compared: the
// arena, EAX and the calls. The tooltip text of ~CControl is a real string
// on the game's heap (empty, own or shared buffer).

#include "game/ui/controls_layout.h"
#include "game/ui/screen_message_link.h"
#include "game/ui/ui_control_fields.h"
#include "game/ui/ui_message.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/throw.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/isv_slist.h"

#if S3RE_WITH_TESTS

#include <windows.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

// The functions under test and their trampolines.
s3re::game::ui::CControl* __fastcall CControl_Construct(ui::CControl* control, void*, RECT rect, std::uint32_t mostDerived);
extern decltype(&CControl_Construct) Original_CControl_Construct;
void __fastcall CControl_Destroy(ui::ElementThis<ui::CControl>* self, void*);
using DestroyFn = decltype(&CControl_Destroy);
extern decltype(&CControl_Destroy) Original_CControl_Destroy;
std::uint32_t __fastcall CControl_OnTimer(ui::ElementThis<ui::CControl>* self, void*);
extern decltype(&CControl_OnTimer) Original_CControl_OnTimer;
std::uint32_t __fastcall CGroupControl_OnTimer(ui::ElementThis<ui::CGroupControl>* self, void*);
extern decltype(&CGroupControl_OnTimer) Original_CGroupControl_OnTimer;
s3re::game::CButton* __fastcall CButton_Construct(CButton* button, void*, RECT rect, std::uint32_t toggle,
                                            std::uint32_t mostDerived);
using ButtonConstructFn = decltype(&CButton_Construct);
extern decltype(&CButton_Construct) Original_CButton_Construct;
void __fastcall CButton_Destroy(ui::ElementThis<CButton>* self, void*);
extern decltype(&CButton_Destroy) Original_CButton_Destroy;
s3re::game::ui::CImageButton* __fastcall CImageButton_Construct(ui::CImageButton* button, void*, const RECT* rect, std::uint32_t toggle,
                                                 std::uint32_t file, std::uint32_t normal, std::uint32_t pressed,
                                                 std::uint32_t hover, std::uint32_t mostDerived);
using ImageButtonConstructFn = decltype(&CImageButton_Construct);
extern decltype(&CImageButton_Construct) Original_CImageButton_Construct;
ui::MessageLink* __fastcall MsgConsoleList_NewLink(watcom::IsvSList* self, void*, const ui::Message* message);
using NewLinkFn = decltype(&MsgConsoleList_NewLink);
extern decltype(&MsgConsoleList_NewLink) Original_MsgConsoleList_NewLink;
std::uint32_t __fastcall CScreen_PostMessage(ui::ElementThis<ui::CScreen>* self, void*, ui::Message message);
using PostMessageFn = decltype(&CScreen_PostMessage);
extern decltype(&CScreen_PostMessage) Original_CScreen_PostMessage;
s3re::game::ui::CScreenGroup* __fastcall CScreenGroup_Construct(ui::CScreenGroup* group, void*, const RECT* rect,
                                                 std::uint32_t mostDerived);
using GroupConstructFn = decltype(&CScreenGroup_Construct);
extern decltype(&CScreenGroup_Construct) Original_CScreenGroup_Construct;
s3re::game::ui::CTextButton* __fastcall CTextButton_Construct(ui::CTextButton* button, void*, const RECT* rect,
                                                const msvc6::String* text, std::uint32_t toggle, std::uint32_t file,
                                                std::uint32_t mostDerived);
using TextButtonConstructFn = decltype(&CTextButton_Construct);
extern decltype(&CTextButton_Construct) Original_CTextButton_Construct;
s3re::game::ui::CTextButton* __fastcall CTextButton_ConstructTextId(ui::CTextButton* button, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t toggle, std::uint32_t file,
                                                      std::uint32_t mostDerived);
using TextButtonConstructIdFn = decltype(&CTextButton_ConstructTextId);
extern decltype(&CTextButton_ConstructTextId) Original_CTextButton_ConstructTextId;
void __fastcall CTextButton_Destroy(ui::ElementThis<ui::CTextButton>* self, void*);
extern decltype(&CTextButton_Destroy) Original_CTextButton_Destroy;
ui::CStaticText* __fastcall CStaticText_ConstructTextId(s3re::game::ui::CStaticText* self, void*, const RECT* rect,
                                                      std::uint32_t textId, std::uint32_t font);
using StaticTextConstructIdFn = decltype(&CStaticText_ConstructTextId);
extern decltype(&CStaticText_ConstructTextId) Original_CStaticText_ConstructTextId;
s3re::game::ui::CGroupControl* __fastcall CGroupControl_Construct(ui::CGroupControl* control, void*, RECT rect, std::uint32_t mostDerived);
extern decltype(&CGroupControl_Construct) Original_CGroupControl_Construct;
s3re::game::ui::CScreen* __fastcall CScreen_Construct(ui::CScreen* screen, void*, std::uint32_t mostDerived);
using ScreenConstructFn = decltype(&CScreen_Construct);
extern decltype(&CScreen_Construct) Original_CScreen_Construct;
s3re::game::ui::CAnimatedButton* __fastcall CAnimatedButton_Construct(ui::CAnimatedButton* button, void*, const RECT* rect,
                                                    std::uint32_t toggle, std::uint32_t a, std::uint32_t b,
                                                    std::uint32_t c, std::uint32_t d, std::uint32_t mostDerived);
using AnimatedButtonConstructFn = decltype(&CAnimatedButton_Construct);
extern decltype(&CAnimatedButton_Construct) Original_CAnimatedButton_Construct;
void* __fastcall CScreenElement_Construct(s3re::game::ui::CScreenElement* self, void*);

namespace {

using ui::Message;
using ui::MessageLink;

// The callees (all ours, in the files named above).
constexpr std::uintptr_t kElementConstruct = 0x00415610;      // CScreenElement::CScreenElement (ours)
constexpr std::uintptr_t kElementConstructRect = 0x00415660;  // CScreenElement::CScreenElement(rect) (ours)
constexpr std::uintptr_t kElementSetRect = 0x004156e0;        // CScreenElement::SetRect (ours)
constexpr std::uintptr_t kElementDestroy = 0x004156b0;        // CScreenElement::~CScreenElement (ours)
S3RE_CODE_CONSTANT std::uintptr_t kElementStackDestroy = S3RE_CODE(0x00427ea0, SListDestructor_427ea0);   // ~WCStack<CScreenElement*> (ours)
S3RE_CODE_CONSTANT std::uintptr_t kBoolStackDestroy = S3RE_CODE(0x00427f10, SListDestructor_427f10);      // ~WCStack<bool> (ours)
constexpr std::uintptr_t kImageButtonDestroyThunk = 0x0041b630;  // ~CImageButton through its adjustor thunk
constexpr std::uintptr_t kIsOffScreen = 0x00415840;           // CScreenElement::IsOffScreen (ours)
constexpr std::uintptr_t kControlConstruct = 0x00417fe0;      // CControl::CControl (ours)
constexpr std::uintptr_t kControlDestroy = 0x004180a0;        // CControl::~CControl (ours)
constexpr std::uintptr_t kControlOnTimer = 0x004183c0;        // CControl::OnTimer (ours)
constexpr std::uintptr_t kShowTooltip = 0x00418550;           // CControl::ShowTooltip (GDI, original)
constexpr std::uintptr_t kButtonConstruct = 0x0041a830;       // CButton::CButton (ours)
constexpr std::uintptr_t kNewLink = 0x00429900;               // WCValSList<MsgConsole>::NewLink (ours)
constexpr std::uintptr_t kListInsert = 0x0060b430;            // WCIsvList::insert (ours)
constexpr std::uintptr_t kGraphicsData = 0x004168c0;          // Dialog::GraphicsData (ours, no arguments)
constexpr std::uintptr_t kImageButtonConstruct = 0x0041abe0;  // CImageButton::CImageButton (ours)
constexpr std::uintptr_t kButtonDestroy = 0x0041a900;         // CButton::~CButton (ours)
constexpr std::uintptr_t kTextAddress = 0x005faaa0;           // CGraphicsData::TextAddress (ours)
constexpr std::uintptr_t kSequenceFrameCount = 0x005fad20;    // CGraphicsData::SequenceFrameCount (ours)
constexpr std::uintptr_t kGroupConstruct = 0x00416c70;        // CScreenGroup::CScreenGroup (ours)

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using ControlConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, RECT rect,
                                                       std::uint32_t mostDerived);

// Where each class's element lies in a complete object.
constexpr std::uint32_t kControlElement = 0x3c;
constexpr std::uint32_t kButtonElement = 0x50;

template <typename T>
T& Field(std::uintptr_t address) {  // raw-ok: fields around a virtual base, see the header
    return *reinterpret_cast<T*>(address);
}

// The vbtable's displacement of the virtual base, for the vbptr at `vbptr`.
std::int32_t Displacement(std::uintptr_t vbptr) {
    return Field<const std::int32_t*>(vbptr)[1];
}

ui::CScreenElement* VirtualBase(std::uintptr_t vbptr) {
    return reinterpret_cast<game::ui::CScreenElement*>(vbptr + Displacement(vbptr));
}

// Stores a class's vtables: its own at the object's start, the element's in
// the virtual base, and the vtordisp just before the base (the base's
// displacement minus the class's own size before it).
void StoreVtables(std::uintptr_t object, std::uint32_t own, std::uint32_t element, std::int32_t classBytes) {
    Field<std::uint32_t>(object) = own;
    Field<std::uint32_t>(reinterpret_cast<std::uintptr_t>(VirtualBase(object + 4))) = element;
    const std::int32_t displacement = Displacement(object + 4);
    Field<std::int32_t>(object + displacement) = displacement - (classBytes - 4);
}

constexpr std::size_t kBytes = 0x2000;
constexpr std::size_t kObject = 0x800;   // the object's start
constexpr std::size_t kTables = 0x1e00;  // vbtables, the fake vtable
constexpr std::size_t kFunctor = 0x1d00; // functor / tooltip objects
constexpr std::size_t kAllocated = 0x1c00;
constexpr std::size_t kText = 0x1a80;        // TextAddress's text
constexpr std::size_t kArgString = 0x1980;   // a string argument (its buffer at 0x1900)
constexpr std::size_t kCaptured = 0x1a00;    // heap strings' contents after a run

struct CallLog {
    std::uintptr_t callee;
    std::uint32_t self;
    std::uint32_t args[6];
    std::uint8_t rect[16];
    bool operator==(const CallLog& o) const { return std::memcmp(this, &o, sizeof(*this)) == 0; }
};

std::uintptr_t g_base = 0;
std::vector<CallLog>* g_log = nullptr;
int g_throwAt = -1;  // the recorded call (its index in the log) that throws a game exception (-1: none)
int g_thrown = 0;    // cases in which a stub threw

// A stub's throw: a game C++ exception (an int), from the g_throwAt-th
// recorded call; the constructors' unwinding then shows in the log.
void MaybeThrow() {
    if (static_cast<int>(g_log->size()) - 1 != g_throwAt) {
        return;
    }
    ++g_thrown;
    static std::uint32_t value = 0x7e57;
    msvc6::ThrowObject(&value, throw_info::kInt);
}
std::uint32_t g_clock = 0;
std::uint32_t g_allocFails = 0;

std::uint32_t Normalize(std::uint32_t value) {
    return value - g_base < kBytes ? 0xbeef0000u + (value - static_cast<std::uint32_t>(g_base)) : value;
}

std::uint32_t Result(std::uintptr_t callee, std::uint32_t self) {
    return static_cast<std::uint32_t>(callee * 7 + g_log->size() * 0x01010101u) ^ Normalize(self);
}

template <std::size_t>
using Dword = std::uint32_t;

// A thiscall stub with N stack dwords; RectArg >= 0: that argument is a
// rect pointer (recorded by contents, not address).
template <std::uintptr_t Callee, int RectArg, std::size_t... I>
std::uint32_t __fastcall Stub(std::uint32_t self, void*, Dword<I>... args) {
    if constexpr (Callee == kGraphicsData) {
        self = 0;  // takes no object: ECX is whatever the caller left there
    }
    const std::uint32_t values[sizeof...(I) + 1] = {args..., 0};
    CallLog entry{Callee, Normalize(self), {}, {}};
    for (std::size_t i = 0; i < sizeof...(I) && i < 6; ++i) {
        entry.args[i] = Normalize(values[i]);
    }
    if constexpr (RectArg >= 0) {
        std::memcpy(entry.rect, reinterpret_cast<const void*>(values[RectArg]), 16);
        entry.args[RectArg] = 0;
    }
    g_log->push_back(entry);
    MaybeThrow();
    std::uint32_t result = Result(Callee, self);
    if constexpr (Callee == kTextAddress) {
        // A text in the arena, or none.
        result = (result & 3) == 0 ? 0 : static_cast<std::uint32_t>(g_base + kText);
    }
    if constexpr (Callee == kNewLink) {
        // A link in the arena (or none), so the insert and the queue see it.
        result = (result & 3) == 0 ? 0 : static_cast<std::uint32_t>(g_base + kAllocated);
    }
    return result;
}

template <std::uintptr_t Callee, int RectArg, std::size_t... I>
void* StubAddress(std::index_sequence<I...>) {
    return reinterpret_cast<void*>(&Stub<Callee, RectArg, I...>);
}

template <std::uintptr_t Callee, int N, int RectArg = -1>
void Install() {
    test::PatchJump(Callee, StubAddress<Callee, RectArg>(std::make_index_sequence<N>{}));
}

constexpr std::uintptr_t kVirtualSlot0 = 1;  // the fake vtable's slot 0 in the log
constexpr std::uintptr_t kAllocatorCall = 2;

std::uint32_t __fastcall FakeSlot0(std::uint32_t self, void*, std::uint32_t argument) {
    g_log->push_back(CallLog{kVirtualSlot0, Normalize(self), {Normalize(argument)}, {}});
    return Result(kVirtualSlot0, self);
}

std::uint32_t __fastcall FakeAllocator(std::uint32_t size) {
    g_log->push_back(CallLog{kAllocatorCall, size, {}, {}});
    return g_allocFails != 0 ? 0 : static_cast<std::uint32_t>(g_base + kAllocated);
}

// The game's operator new and delete, for a constructor whose vectors are
// C++ members: a block in the arena or none (they never throw).
std::uint32_t __cdecl FakeOperatorNew(std::uint32_t size) {
    g_log->push_back(CallLog{msvc6::kOperatorNew, size, {}, {}});
    return (Result(msvc6::kOperatorNew, size) & 3) == 0 ? 0 : static_cast<std::uint32_t>(g_base + kAllocated);
}
std::uint32_t __cdecl FakeOperatorDelete(std::uint32_t block) {
    g_log->push_back(CallLog{msvc6::kOperatorDelete, Normalize(block), {}, {}});
    return Result(msvc6::kOperatorDelete, block);
}
struct FakeHeap {
    test::ScopedJump operatorNew{msvc6::kOperatorNew, reinterpret_cast<const void*>(&FakeOperatorNew)};
    test::ScopedJump operatorDelete{msvc6::kOperatorDelete, reinterpret_cast<const void*>(&FakeOperatorDelete)};
};

DWORD WINAPI FakeTimeGetTime() {
    g_clock += 977;
    return g_clock;
}

void InstallStubs() {
    Install<kElementConstruct, 0>();
    Install<kElementConstructRect, 1, 0>();
    Install<kElementSetRect, 1, 0>();
    Install<kIsOffScreen, 0>();
    Install<kControlConstruct, 5>();
    Install<kControlDestroy, 0>();
    Install<kControlOnTimer, 0>();
    Install<kShowTooltip, 0>();
    Install<kButtonConstruct, 6>();
    Install<kNewLink, 1, 0>();  // (the message: a stack slot, by contents)
    Install<kListInsert, 1>();
    Install<kGraphicsData, 0>();
    Install<kTextAddress, 2>();
    Install<kSequenceFrameCount, 1>();
    Install<kImageButtonConstruct, 7>();
    Install<kButtonDestroy, 0>();
    Install<kGroupConstruct, 2, 0>();
    Install<kElementDestroy, 0>();
    Install<kElementStackDestroy, 0>();
    Install<kBoolStackDestroy, 0>();
    Install<kImageButtonDestroyThunk, 0>();
    const void* clock = reinterpret_cast<const void*>(&FakeTimeGetTime);
    test::PatchBytes(reinterpret_cast<std::uintptr_t>(&g_importTimeGetTime), &clock, sizeof(clock));
}

void RemoveStubs() {
    test::UnpatchBytes(reinterpret_cast<std::uintptr_t>(&g_importTimeGetTime));
    for (std::uintptr_t callee : {kImageButtonDestroyThunk, kBoolStackDestroy, kElementStackDestroy,
                                  kElementDestroy, kGroupConstruct, kButtonDestroy,
                                  kImageButtonConstruct, kSequenceFrameCount, kTextAddress,
                                  kGraphicsData, kListInsert, kNewLink, kButtonConstruct, kShowTooltip, kControlOnTimer,
                                  kControlDestroy, kControlConstruct, kIsOffScreen, kElementSetRect,
                                  kElementConstructRect, kElementConstruct}) {
        test::UnpatchJump(callee);
    }
}

// The members that run for real while one is compared: the one under test
// (a callee of others), and for a C++ constructor those of its bases, which
// the compiler calls.
using Unstubbed = std::initializer_list<std::uintptr_t>;

void Put32(std::uint8_t* buffer, std::size_t offset, std::uint32_t value) {
    std::memcpy(buffer + offset, &value, 4);
}

std::uint32_t Address(const std::uint8_t* buffer, std::size_t offset) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(buffer + offset));
}

// A vbptr at `offset` pointing at a vbtable (slot k) whose displacement
// lands the virtual base `base` bytes after the vbptr, or a little further
// (never inside the class's own fields: the vtable stores would overwrite
// them, in the original too).
void VbTable(test::Rng& rng, std::uint8_t* buffer, std::size_t offset, std::int32_t base, int k) {
    const std::size_t table = kTables + 8 * k;
    Put32(buffer, offset, Address(buffer, table));
    const std::int32_t displacement = base + 4 * rng.Range(0, 4);
    Put32(buffer, table + 4, static_cast<std::uint32_t>(displacement));
}

// A functor/tooltip object at kFunctor + 0x10 * k whose vtable is the fake
// one (slot 0 = FakeSlot0); returns its address.
std::uint32_t FakeObject(std::uint8_t* buffer, int k) {
    const std::size_t vtable = kTables + 0x100;
    Put32(buffer, vtable, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&FakeSlot0)));
    Put32(buffer, kFunctor + 0x10 * k, Address(buffer, vtable));
    return Address(buffer, kFunctor + 0x10 * k);
}

struct Run {
    std::uint32_t eax;
    std::vector<CallLog> calls;
};

int CatchThrown(const EXCEPTION_POINTERS* info) {
    return info->ExceptionRecord->ExceptionCode == 0xE06D7363u ? EXCEPTION_EXECUTE_HANDLER
                                                               : EXCEPTION_CONTINUE_SEARCH;
}

// The member, with a stub's exception caught (EAX: a marker then).
template <typename Call>
std::uint32_t CallGuarded(const Call& call, std::uint8_t* buffer, std::uint64_t seed) {
    __try {
        return call(buffer, seed);
    } __except (CatchThrown(GetExceptionInformation())) {
        return 0x7e570000u;
    }
}

template <typename Setup, typename Call>
bool Compare(test::Context& ctx, const char* name, const Unstubbed& unstubbed, int cases, Setup setup, Call callOriginal,
             Call callOurs, std::uint32_t eaxMask = 0xffffffffu) {
    static std::uint8_t buffer[kBytes], afterOriginal[kBytes];
    InstallStubs();
    bool ok = true;
    {
        for (const std::uintptr_t address : unstubbed) {
            test::UnpatchJump(address);
        }
        for (int i = 0; ok && i < cases; ++i) {
            const std::uint64_t seed = ctx.rng().Next64();
            const std::uint32_t clock = ctx.rng().Next32();
            auto run = [&](const Call& call, Run& out) {
                test::Rng rng(seed);
                setup(rng, buffer);
                g_base = reinterpret_cast<std::uintptr_t>(buffer);
                g_log = &out.calls;
                g_clock = clock;
                g_allocFails = static_cast<std::uint32_t>(seed >> 60) & 1;
                // One case in four: the n-th recorded call throws.
                g_throwAt = ((seed >> 36) & 3) == 0 ? static_cast<int>((seed >> 40) % 8) : -1;
                out.eax = Normalize(CallGuarded(call, buffer, seed) & eaxMask);
                g_throwAt = -1;
                g_log = nullptr;
            };
            Run a{}, b{};
            run(callOriginal, a);
            std::memcpy(afterOriginal, buffer, kBytes);
            run(callOurs, b);
            if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT_EQ(a.calls.size(), b.calls.size()) ||
                !S3RE_EXPECT(a.calls == b.calls) || !S3RE_EXPECT_MEM_EQ(afterOriginal, buffer, kBytes)) {
                ctx.Fail(__FILE__, __LINE__, "  %s case %d", name, i);
                ok = false;
            }
        }
    }
    RemoveStubs();
    return ok;
}

using CallFn = std::uint32_t (*)(std::uint8_t*, std::uint64_t);

std::uint32_t Arg(std::uint64_t seed, int k) {
    return test::Rng(seed * 31 + static_cast<std::uint64_t>(k)).Next32();
}

RECT ArgRect(std::uint64_t seed) {
    return RECT{static_cast<LONG>(Arg(seed, 10)), static_cast<LONG>(Arg(seed, 11)), static_cast<LONG>(Arg(seed, 12)),
                static_cast<LONG>(Arg(seed, 13))};
}

std::uint32_t MostDerived(std::uint64_t seed) {
    const std::uint32_t v = Arg(seed, 20);
    return (v & 3) == 0 ? 0 : (v & 3) == 1 ? 1 : v;
}

// The members (ours or wrong ones) under test.
struct Members {
    ControlConstructFn controlConstruct = test::AnyFunction(&CControl_Construct);
    DestroyFn controlDestroy = &CControl_Destroy;
    Thiscall0 onTimer = test::AnyFunction(&CControl_OnTimer);
    Thiscall0 tick = test::AnyFunction(&CGroupControl_OnTimer);
    ButtonConstructFn buttonConstruct = &CButton_Construct;
    Thiscall0 buttonDestroy = test::AnyFunction(&CButton_Destroy);
    ImageButtonConstructFn imageButtonConstruct = &CImageButton_Construct;
    NewLinkFn newLink = &MsgConsoleList_NewLink;
    PostMessageFn postMessage = &CScreen_PostMessage;
    GroupConstructFn groupConstruct = &CScreenGroup_Construct;
    TextButtonConstructFn textButtonConstruct = &CTextButton_Construct;
    TextButtonConstructIdFn textButtonConstructId = &CTextButton_ConstructTextId;
    Thiscall0 textButtonDestroy = test::AnyFunction(&CTextButton_Destroy);
    StaticTextConstructIdFn staticTextConstructId = &CStaticText_ConstructTextId;
    AnimatedButtonConstructFn animatedButtonConstruct = &CAnimatedButton_Construct;
    ControlConstructFn groupControlConstruct = test::AnyFunction(&CGroupControl_Construct);
    ScreenConstructFn screenConstruct = &CScreen_Construct;
};

const Members* g_members = nullptr;

void RandomArena(test::Rng& rng, std::uint8_t* buffer) {
    rng.Fill(buffer, kBytes);
}

// A constructor's arena: the vbptr (+4) set up for the base at `element`.
template <std::int32_t Element>
void ConstructorArena(test::Rng& rng, std::uint8_t* buffer) {
    RandomArena(rng, buffer);
    VbTable(rng, buffer, kObject + 4, Element - 4, 0);
}

// A control (element at kObject + 0x3c) with mouse_inside, tooltip, the
// last movement time and a timer functor varied.
void ControlArena(test::Rng& rng, std::uint8_t* buffer) {
    RandomArena(rng, buffer);
    VbTable(rng, buffer, kObject + 4, 0x38, 0);
    std::int32_t displacement = 0;
    std::memcpy(&displacement, buffer + kTables + 4, 4);
    const std::size_t element = kObject + 4 + displacement;
    buffer[element + 0x1d] = rng.Chance(1, 4) ? 0 : static_cast<std::uint8_t>(rng.Chance(1, 2) ? 1 : rng.Next32());
    Put32(buffer, kObject + 0x20, rng.Chance(2, 3) ? 0 : FakeObject(buffer, 0));
    Put32(buffer, kObject + 0x08, rng.Chance(1, 3) ? 0 : FakeObject(buffer, 1));
}

// ~CControl's tooltip text: empty, an own buffer or a shared one (count
// 1..0xfe or frozen 0xff), on the game heap.
void ControlStringArena(test::Rng& rng, std::uint8_t* buffer) {
    ControlArena(rng, buffer);
    auto* text = reinterpret_cast<msvc6::String*>(buffer + kObject + 0x10);
    text->ptr = nullptr;
    text->len = 0;
    text->res = 0;
    if (rng.Chance(1, 4)) {
        return;
    }
    const std::uint32_t length = rng.Below(40);
    const std::uint32_t capacity = length + rng.Below(8);
    auto* block = static_cast<char*>(msvc6::GameOperatorNew(capacity + 2));
    const std::uint32_t pick = rng.Below(4);
    block[0] = static_cast<char>(pick == 0 ? 0 : pick == 1 ? 0xff : 1 + rng.Below(0xfd));
    for (std::uint32_t i = 0; i < length; ++i) {
        block[1 + i] = static_cast<char>('a' + rng.Below(26));
    }
    block[1 + length] = 0;
    text->ptr = block + 1;
    text->len = length;
    text->res = capacity;
}

// A string member that ended up with a buffer on the heap: its count byte
// and text are copied into the arena, the pointer replaced by a marker and
// the buffer freed (the member holds its only reference).
void CaptureString(std::uint8_t* buffer, std::size_t offset) {
    auto* text = reinterpret_cast<msvc6::String*>(buffer + offset);
    const auto ptr = reinterpret_cast<std::uint32_t>(text->ptr);
    if (ptr == 0 || Normalize(ptr) != ptr) {
        return;  // none, or in the arena (compared there)
    }
    const std::size_t bytes = text->len + 2 < 127 ? text->len + 2 : 127;
    std::memcpy(buffer + kCaptured, text->ptr - 1, bytes);
    msvc6::GameOperatorDelete(text->ptr - 1);
    text->ptr = reinterpret_cast<char*>(0xc0de0000u);
}

// A text for TextAddress (random letters, sometimes empty) and a string
// argument in the arena: its own buffer (count 0, shared or frozen) or
// none.
void TextArena(test::Rng& rng, std::uint8_t* buffer) {
    const std::uint32_t length = rng.Chance(1, 5) ? 0 : rng.Below(40);
    for (std::uint32_t i = 0; i < length; ++i) {
        buffer[kText + i] = static_cast<std::uint8_t>('A' + rng.Below(26));
    }
    buffer[kText + length] = 0;
    auto* text = reinterpret_cast<msvc6::String*>(buffer + kArgString);
    const std::uint32_t argLength = rng.Chance(1, 5) ? 0 : rng.Below(40);
    const std::uint8_t counts[] = {0, 0, 1, 0xfd, 0xfe, 0xff};
    buffer[0x1900] = counts[rng.Below(6)];
    for (std::uint32_t i = 0; i < argLength; ++i) {
        buffer[0x1901 + i] = static_cast<std::uint8_t>('a' + rng.Below(26));
    }
    buffer[0x1901 + argLength] = 0;
    text->ptr = rng.Chance(1, 6) ? nullptr : reinterpret_cast<char*>(buffer + 0x1901);
    text->len = text->ptr != nullptr ? argLength : 0;
    text->res = text->len + rng.Below(4);
}

template <std::int32_t Element>
void ConstructorTextArena(test::Rng& rng, std::uint8_t* buffer) {
    ConstructorArena<Element>(rng, buffer);
    TextArena(rng, buffer);
}

void CompareAll(test::Context& ctx, const Members& ours, int cases) {
    g_members = &ours;
    // CControl::CControl: this = the object.
    Compare(
        ctx, "CControl::CControl", {kControlConstruct, kElementConstructRect, kElementDestroy}, cases, ConstructorArena<0x3c>,
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Original_CControl_Construct(reinterpret_cast<ui::CControl*>(b + kObject),
                                                                          nullptr, ArgRect(s), MostDerived(s))));
        }},
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            return static_cast<std::uint32_t>(
                g_members->controlConstruct(reinterpret_cast<std::uintptr_t>(b + kObject), nullptr, ArgRect(s), MostDerived(s)));
        }});
    // ~CControl: the text's buffer is freed (or its count lowered) by both;
    // a fresh copy is set up for each run, and any surviving buffer is
    // compared through the arena (the count byte) and then freed.
    Compare(
        ctx, "CControl::~CControl", {kControlDestroy}, cases, ControlStringArena,
        CallFn{[](std::uint8_t* b, std::uint64_t) {
            const auto* text = reinterpret_cast<msvc6::String*>(b + kObject + 0x10);
            char* block = text->ptr != nullptr ? text->ptr - 1 : nullptr;
            const std::uint8_t count = block != nullptr ? static_cast<std::uint8_t>(block[0]) : 0;
            Original_CControl_Destroy(reinterpret_cast<ui::ElementThis<ui::CControl>*>(b + kObject + 0x3c), nullptr);
            const std::uint32_t after = block != nullptr && count != 0 && count != 0xff ? static_cast<std::uint8_t>(block[0]) : 0x100;
            if (after != 0x100) {  // noqa-style: past any count byte
                msvc6::GameOperatorDelete(block);
            }
            return after;
        }},
        CallFn{[](std::uint8_t* b, std::uint64_t) {
            const auto* text = reinterpret_cast<msvc6::String*>(b + kObject + 0x10);
            char* block = text->ptr != nullptr ? text->ptr - 1 : nullptr;
            const std::uint8_t count = block != nullptr ? static_cast<std::uint8_t>(block[0]) : 0;
            g_members->controlDestroy(reinterpret_cast<ui::ElementThis<ui::CControl>*>(b + kObject + 0x3c), nullptr);
            const std::uint32_t after = block != nullptr && count != 0 && count != 0xff ? static_cast<std::uint8_t>(block[0]) : 0x100;
            if (after != 0x100) {  // noqa-style: past any count byte
                msvc6::GameOperatorDelete(block);
            }
            return after;
        }});
    Compare(
        ctx, "CControl::OnTimer", {kControlOnTimer}, cases, ControlArena,
        CallFn{[](std::uint8_t* b, std::uint64_t) {
            return Original_CControl_OnTimer(reinterpret_cast<ui::ElementThis<ui::CControl>*>(b + kObject + 0x3c), nullptr);
        }},
        CallFn{[](std::uint8_t* b, std::uint64_t) {
            return g_members->onTimer(reinterpret_cast<std::uintptr_t>(b + kObject + 0x3c), nullptr);
        }},
        0xff);
    // CGroupControl::OnTimer: this = kObject + 0x3c + 0x7c; the group's vbptr
    // at this - 0xb4.
    Compare(
        ctx, "CGroupControl::OnTimer", {}, cases,
        [](test::Rng& rng, std::uint8_t* buffer) {
            RandomArena(rng, buffer);
            VbTable(rng, buffer, kObject + 0x3c + 0x7c - 0xb4, 0x100, 1);
        },
        CallFn{[](std::uint8_t* b, std::uint64_t) {
            return Original_CGroupControl_OnTimer(reinterpret_cast<ui::ElementThis<ui::CGroupControl>*>(b + kObject + 0x3c + 0x7c), nullptr);
        }},
        CallFn{[](std::uint8_t* b, std::uint64_t) {
            return g_members->tick(reinterpret_cast<std::uintptr_t>(b + kObject + 0x3c + 0x7c), nullptr);
        }});
    Compare(
        ctx, "CButton::CButton", {kButtonConstruct}, cases, ConstructorArena<0x50>,
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Original_CButton_Construct(reinterpret_cast<CButton*>(b + kObject),
                                                                         nullptr, ArgRect(s), Arg(s, 1), MostDerived(s))));
        }},
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_members->buttonConstruct(
                reinterpret_cast<CButton*>(b + kObject), nullptr, ArgRect(s), Arg(s, 1), MostDerived(s))));
        }});
    Compare(
        ctx, "CButton::~CButton", {}, cases,
        [](test::Rng& rng, std::uint8_t* buffer) {
            RandomArena(rng, buffer);
            VbTable(rng, buffer, kObject + 4, 0x4c, 0);
            buffer[kObject + 0x49] = rng.Chance(1, 3) ? 0 : static_cast<std::uint8_t>(1 + rng.Below(255));
            Put32(buffer, kObject + 0x40, rng.Chance(1, 3) ? 0 : FakeObject(buffer, 2));
        },
        CallFn{[](std::uint8_t* b, std::uint64_t) {
            Original_CButton_Destroy(reinterpret_cast<ui::ElementThis<CButton>*>(b + kObject + 0x50), nullptr);
            return 0u;
        }},
        CallFn{[](std::uint8_t* b, std::uint64_t) {
            g_members->buttonDestroy(reinterpret_cast<std::uintptr_t>(b + kObject + 0x50), nullptr);
            return 0u;
        }});
    // CImageButton: the rect argument points into the arena.
    Compare(
        ctx, "CImageButton::CImageButton", {}, cases, ConstructorArena<0x60>,
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Original_CImageButton_Construct(
                reinterpret_cast<s3re::game::ui::CImageButton*>(b + kObject), nullptr, reinterpret_cast<const RECT*>(b + 0x100),
                Arg(s, 1), Arg(s, 2), Arg(s, 3), Arg(s, 4), Arg(s, 5), MostDerived(s))));
        }},
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                g_members->imageButtonConstruct(reinterpret_cast<s3re::game::ui::CImageButton*>(b + kObject), nullptr,
                                                reinterpret_cast<const RECT*>(b + 0x100), Arg(s, 1), Arg(s, 2),
                                                Arg(s, 3), Arg(s, 4), Arg(s, 5), MostDerived(s))));
        }});
    // NewLink: the list's allocator (fake, sometimes failing) or operator
    // new (that link's contents are compared, then freed).
    Compare(
        ctx, "WCValSList<MsgConsole>::NewLink", {kNewLink}, cases,
        [](test::Rng& rng, std::uint8_t* buffer) {
            RandomArena(rng, buffer);
            Put32(buffer, kObject + 0x10,
                  rng.Chance(1, 2) ? 0 : static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&FakeAllocator)));
        },
        CallFn{[](std::uint8_t* b, std::uint64_t) {
            MessageLink* link = Original_MsgConsoleList_NewLink(reinterpret_cast<watcom::IsvSList*>(b + kObject), nullptr,
                                                                reinterpret_cast<const Message*>(b + 0x100));
            return Normalize(reinterpret_cast<std::uint32_t>(link)) == reinterpret_cast<std::uint32_t>(link) &&
                           link != nullptr
                       ? [&] {
                             std::memcpy(b + 0x1b00, link, sizeof(*link));
                             msvc6::GameOperatorDelete(link);
                             return 0x12345678u;
                         }()
                       : reinterpret_cast<std::uint32_t>(link);
        }},
        CallFn{[](std::uint8_t* b, std::uint64_t) {
            MessageLink* link = g_members->newLink(reinterpret_cast<watcom::IsvSList*>(b + kObject), nullptr,
                                                   reinterpret_cast<const Message*>(b + 0x100));
            return Normalize(reinterpret_cast<std::uint32_t>(link)) == reinterpret_cast<std::uint32_t>(link) &&
                           link != nullptr
                       ? [&] {
                             std::memcpy(b + 0x1b00, link, sizeof(*link));
                             msvc6::GameOperatorDelete(link);
                             return 0x12345678u;
                         }()
                       : reinterpret_cast<std::uint32_t>(link);
        }});
    Compare(
        ctx, "CScreen::PostMessage", {}, cases, RandomArena,
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            const auto m = std::bit_cast<ui::Message>(std::array<std::uint32_t, 5>{Arg(s, 0), Arg(s, 1), Arg(s, 2), Arg(s, 3), Arg(s, 4)});
            return Original_CScreen_PostMessage(reinterpret_cast<ui::ElementThis<ui::CScreen>*>(b + kObject), nullptr, m);
        }},
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            const auto m = std::bit_cast<ui::Message>(std::array<std::uint32_t, 5>{Arg(s, 0), Arg(s, 1), Arg(s, 2), Arg(s, 3), Arg(s, 4)});
            return g_members->postMessage(reinterpret_cast<ui::ElementThis<ui::CScreen>*>(b + kObject), nullptr, m);
        }});

    // CScreenGroup::CScreenGroup: the rect in the arena; its own stub is
    // removed while it is compared; the children vector's constructor and
    // destructor (0x428e70, 0x427e40) run.
    {
        const FakeHeap heap;
        Compare(
            ctx, "CScreenGroup::CScreenGroup", {kGroupConstruct, kElementConstructRect, kElementDestroy}, cases,
            ConstructorArena<0x80>, CallFn{[](std::uint8_t* b, std::uint64_t s) {
                return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Original_CScreenGroup_Construct(
                    reinterpret_cast<s3re::game::ui::CScreenGroup*>(b + kObject), nullptr, reinterpret_cast<const RECT*>(b + 0x100),
                    MostDerived(s))));
            }},
            CallFn{[](std::uint8_t* b, std::uint64_t s) {
                return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                    g_members->groupConstruct(reinterpret_cast<s3re::game::ui::CScreenGroup*>(b + kObject), nullptr,
                                              reinterpret_cast<const RECT*>(b + 0x100), MostDerived(s))));
            }});
    }
    // The CTextButton constructors: the text member's heap buffer (when it
    // got one) captured after the run.
    Compare(
        ctx, "CTextButton::CTextButton", {}, cases, ConstructorTextArena<0x74>,
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            const auto r = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Original_CTextButton_Construct(
                reinterpret_cast<s3re::game::ui::CTextButton*>(b + kObject), nullptr, reinterpret_cast<const RECT*>(b + 0x100),
                reinterpret_cast<const msvc6::String*>(b + kArgString), Arg(s, 1), Arg(s, 2), MostDerived(s))));
            CaptureString(b, kObject + 0x5c);
            return r;
        }},
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            const auto r = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_members->textButtonConstruct(
                reinterpret_cast<s3re::game::ui::CTextButton*>(b + kObject), nullptr,
                reinterpret_cast<const RECT*>(b + 0x100), reinterpret_cast<const msvc6::String*>(b + kArgString),
                Arg(s, 1), Arg(s, 2), MostDerived(s))));
            CaptureString(b, kObject + 0x5c);
            return r;
        }});
    Compare(
        ctx, "CTextButton::CTextButton(text id)", {}, cases, ConstructorTextArena<0x74>,
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            const auto r = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Original_CTextButton_ConstructTextId(
                reinterpret_cast<s3re::game::ui::CTextButton*>(b + kObject), nullptr, reinterpret_cast<const RECT*>(b + 0x100),
                Arg(s, 0), Arg(s, 1), Arg(s, 2), MostDerived(s))));
            CaptureString(b, kObject + 0x5c);
            return r;
        }},
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            const auto r = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_members->textButtonConstructId(
                reinterpret_cast<s3re::game::ui::CTextButton*>(b + kObject), nullptr,
                reinterpret_cast<const RECT*>(b + 0x100), Arg(s, 0), Arg(s, 1), Arg(s, 2), MostDerived(s))));
            CaptureString(b, kObject + 0x5c);
            return r;
        }});
    Compare(
        // (its bases run for real on both sides: C++ calls them directly)
        ctx, "CStaticText::CStaticText(text id)", {kElementDestroy}, cases, ConstructorTextArena<0x20>,
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            const auto r = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Original_CStaticText_ConstructTextId(
                reinterpret_cast<s3re::game::ui::CStaticText*>(b + kObject), nullptr, reinterpret_cast<const RECT*>(b + 0x100 + (s & 0xc)),
                Arg(s, 0), (s & 0x30) == 0 ? 0 : Arg(s, 1))));
            CaptureString(b, kObject + 0x28);
            return r;
        }},
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            const auto r = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_members->staticTextConstructId(
                reinterpret_cast<s3re::game::ui::CStaticText*>(b + kObject), nullptr,
                reinterpret_cast<const RECT*>(b + 0x100 + (s & 0xc)), Arg(s, 0), (s & 0x30) == 0 ? 0 : Arg(s, 1))));
            CaptureString(b, kObject + 0x28);
            return r;
        }});
    // ~CTextButton: a real string at +0x5c (as ~CControl's test).
    Compare(
        ctx, "CTextButton::~CTextButton", {}, cases,
        [](test::Rng& rng, std::uint8_t* buffer) {
            ControlStringArena(rng, buffer);
            std::memcpy(buffer + kObject + 0x5c, buffer + kObject + 0x10, sizeof(msvc6::String));
            std::memset(buffer + kObject + 0x10, 0, sizeof(msvc6::String));
        },
        CallFn{[](std::uint8_t* b, std::uint64_t) {
            const auto* text = reinterpret_cast<msvc6::String*>(b + kObject + 0x5c);
            char* block = text->ptr != nullptr ? text->ptr - 1 : nullptr;
            const std::uint8_t count = block != nullptr ? static_cast<std::uint8_t>(block[0]) : 0;
            Original_CTextButton_Destroy(reinterpret_cast<ui::ElementThis<ui::CTextButton>*>(b + kObject + 0x74), nullptr);
            const std::uint32_t after = block != nullptr && count != 0 && count != 0xff ? static_cast<std::uint8_t>(block[0]) : 0x100;
            if (after != 0x100) {  // noqa-style: past any count byte
                msvc6::GameOperatorDelete(block);
            }
            return after;
        }},
        CallFn{[](std::uint8_t* b, std::uint64_t) {
            const auto* text = reinterpret_cast<msvc6::String*>(b + kObject + 0x5c);
            char* block = text->ptr != nullptr ? text->ptr - 1 : nullptr;
            const std::uint8_t count = block != nullptr ? static_cast<std::uint8_t>(block[0]) : 0;
            g_members->textButtonDestroy(reinterpret_cast<std::uintptr_t>(b + kObject + 0x74), nullptr);
            const std::uint32_t after = block != nullptr && count != 0 && count != 0xff ? static_cast<std::uint8_t>(block[0]) : 0x100;
            if (after != 0x100) {  // noqa-style: past any count byte
                msvc6::GameOperatorDelete(block);
            }
            return after;
        }});
    // (their group part, with the children vector, runs)
    {
        const FakeHeap heap;
        Compare(
            ctx, "CGroupControl::CGroupControl",
            {kElementConstructRect, kControlConstruct, kGroupConstruct, kControlDestroy, kElementDestroy}, cases,
            [](test::Rng& rng, std::uint8_t* buffer) {
                ConstructorArena<0xb8>(rng, buffer);
                // Both vbptrs lead to the one element there is.
                std::uint32_t fromControl = 0;
                std::memcpy(&fromControl, buffer + kTables + 4, 4);
                Put32(buffer, kObject + 0x3c, Address(buffer, kTables + 8));
                Put32(buffer, kTables + 12, fromControl - 0x38);
            },
            CallFn{[](std::uint8_t* b, std::uint64_t s) {
                return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Original_CGroupControl_Construct(
                    reinterpret_cast<s3re::game::ui::CGroupControl*>(b + kObject), nullptr, ArgRect(s), MostDerived(s))));
            }},
            CallFn{[](std::uint8_t* b, std::uint64_t s) {
                return static_cast<std::uint32_t>(
                    g_members->groupControlConstruct(reinterpret_cast<std::uintptr_t>(b + kObject), nullptr, ArgRect(s),
                                                     MostDerived(s)));
            }});
        Compare(
            ctx, "CScreen::CScreen", {kElementConstruct, kGroupConstruct, kElementDestroy}, cases, ConstructorArena<0x98>, CallFn{[](std::uint8_t* b, std::uint64_t s) {
                return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(
                    Original_CScreen_Construct(reinterpret_cast<s3re::game::ui::CScreen*>(b + kObject), nullptr, MostDerived(s))));
            }},
            CallFn{[](std::uint8_t* b, std::uint64_t s) {
                return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_members->screenConstruct(
                    reinterpret_cast<s3re::game::ui::CScreen*>(b + kObject), nullptr, MostDerived(s))));
            }});
    }
    // CAnimatedButton: the first sequence sometimes -1.
    Compare(
        ctx, "CAnimatedButton::CAnimatedButton", {}, cases, ConstructorArena<0x68>,
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Original_CAnimatedButton_Construct(
                reinterpret_cast<s3re::game::ui::CAnimatedButton*>(b + kObject), nullptr, reinterpret_cast<const RECT*>(b + 0x100),
                Arg(s, 1), (s & 0x300) == 0 ? 0xffffffffu : Arg(s, 2), Arg(s, 3), Arg(s, 4), Arg(s, 5), MostDerived(s))));
        }},
        CallFn{[](std::uint8_t* b, std::uint64_t s) {
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_members->animatedButtonConstruct(
                reinterpret_cast<s3re::game::ui::CAnimatedButton*>(b + kObject), nullptr,
                reinterpret_cast<const RECT*>(b + 0x100), Arg(s, 1), (s & 0x300) == 0 ? 0xffffffffu : Arg(s, 2),
                Arg(s, 3), Arg(s, 4), Arg(s, 5), MostDerived(s))));
        }});
}

// Wrong implementations.
ui::CControl* __fastcall WrongControlConstruct(ui::CControl* self, void* edx, RECT rect, std::uint32_t mostDerived) {
    CControl_Construct(self, edx, rect, mostDerived);
    self->tooltip_text.allocator = 0;  // the allocator byte is the argument's
    return self;
}
std::uint32_t __fastcall WrongOnTimer(std::uintptr_t self, void*) {
    // Ignores the tooltip delay.
    const std::uintptr_t object = self - kControlElement;
    auto* control = reinterpret_cast<ui::CControl*>(object);
    if (VirtualBase(object + 4)->mouse_inside != 0 &&
        control->tooltip == 0) {
        control->ShowTooltip();
    }
    if (control->timer_functor == 0) {
        return 0;
    }
    return control->timer_functor->Invoke(VirtualBase(object + 4)) |
           1;
}
s3re::game::ui::CAnimatedButton* __fastcall WrongAnimatedButton(ui::CAnimatedButton* self, void* edx, const RECT* rect, std::uint32_t toggle,
                                             std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d,
                                             std::uint32_t mostDerived) {
    return CAnimatedButton_Construct(self, edx, rect, toggle, a, b, d, c, mostDerived);  // not swapped
}
std::uintptr_t __fastcall WrongButtonNoUnwinding(std::uintptr_t self, void*, RECT rect, std::uint32_t toggle,
                                                 std::uint32_t mostDerived) {
    // The virtual base is not destroyed when CControl's constructor throws.
    if (mostDerived != 0) {
        Field<std::uint32_t>(self + 4) = vbtables::kCButton;
        S3RE_CALL(kElementConstruct, CScreenElement_Construct)(reinterpret_cast<s3re::game::ui::CScreenElement*>(self + kButtonElement), nullptr);
    }
    S3RE_CALL(kControlConstruct, CControl_Construct)(reinterpret_cast<s3re::game::ui::CControl*>(self), nullptr, rect, 0);
    auto* button = reinterpret_cast<CButton*>(self);
    button->click_functor = 0;
    button->press_functor = 0;
    button->state_functor = 0;
    button->command_id = 0;
    button->toggle = static_cast<std::uint8_t>(toggle & 1);
    button->pressed = 0;
    button->checked = 0;
    StoreVtables(self, vtables::kCButton, vtables::kCButton_element, kButtonElement);
    return self;
}
std::uint32_t __fastcall WrongButtonDestroy(std::uintptr_t self, void*) {
    // Forgets the state listener.
    const std::uintptr_t object = self - kButtonElement;
    StoreVtables(object, vtables::kCButton, vtables::kCButton_element, kButtonElement);
    return S3RE_CALL_AS(kControlDestroy, CControl_Destroy, Thiscall0)(object + kControlElement, nullptr);
}

}  // namespace

S3RE_TEST(UiControls_MatchOriginal) {
    g_thrown = 0;
    CompareAll(ctx, Members{}, 400);
    S3RE_EXPECT(g_thrown > 200);  // the unwinding was exercised
}

S3RE_TEST(UiControls_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 5; ++k) {
        Members wrong;
        if (k == 4) {
            wrong.buttonConstruct = test::AnyFunction(&WrongButtonNoUnwinding);
        } else if (k == 3) {
            wrong.animatedButtonConstruct = &WrongAnimatedButton;
        } else if (k == 0) {
            wrong.controlConstruct = test::AnyFunction(&WrongControlConstruct);
        } else if (k == 1) {
            wrong.onTimer = &WrongOnTimer;
        } else {
            wrong.buttonDestroy = &WrongButtonDestroy;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 60);
        S3RE_EXPECT(probe.failures() > 0);
    }
}

}  // namespace s3re::game
#endif  // S3RE_WITH_TESTS

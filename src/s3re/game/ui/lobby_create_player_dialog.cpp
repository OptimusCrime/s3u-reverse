// Menus::priv::CCreatePlayerDialog::CCreatePlayerDialog (0x0043bf90;
// Dirk\LobbyDialogs.cpp, r19-part2). thiscall (graphics, owner,
// mostDerived) ret 0xc. EAX = this. The lobby's "create player" dialog:
// three edit lines with their captions, OK and Cancel.
//
//   most derived: vbptrs +4 = 0x656dfc, +0x3c = 0x656df4, the virtual base
//     CScreenElement() 0x415610 at +0x48c (EH state 0);
//   CDialog(rect, background, not most derived) 0x427850 with the rect
//     ScaleBy4(50, 40, 150, 90) (Lobby_ScaleBy4_44c450 into a local, passed
//     by value) and the background GuiImagePointer(0x2001b) 0x5fac70 of
//     `graphics` (its result written into the mostDerived argument's slot);
//   +0xc0 = owner, +0xc4 = graphics;
//   three CEditControls 0x418820 (rect by value, a string by value built
//     from "" by string_from_cstr 0x401a10 (text, -1), most derived 1) at
//     +0xc8 (87, 45, 145, 51), +0x158 (87, 53, 145, 59), +0x1e8 (87, 61,
//     145, 67);
//   three CStaticTexts 0x41c680 (&rect, text id, 0x24) at +0x278 (55, 45,
//     85, 51; 0x9006d), +0x2bc (55, 53, 85, 59; 0x9006e), +0x300 (55, 61,
//     85, 67; 0x9006f);
//   two CTextButtons 0x41b640 (&rect, text id, 0, 0x20001, 1): OK +0x344
//     (120, 79, 145, 85; 0x9006b), Cancel +0x3d8 (90, 79, 115, 85; 0x9006c);
//   the member functor +0x470 {vtable 0x656df0, this, OnConfirm 0x43c670,
//     0, 0}; the vtables (+0 0x656de8, +0x38 0x656ddc, the element
//     0x656d58) and the vtordisp before the element (displacement - 0x488);
//   the OK button's action +0x37c = &functor, +0x41c = 1, the edits' flag
//     bytes (+0x10d; +0x19d, +0x19f; +0x22d, +0x22f) = 1, each edit
//     SetMaxLength(32) 0x418e50 and its element's virtual slot 6 (1);
//   the group part +0x38 AddChild 0x416f10: the three edits' elements, the
//     three texts, the two buttons' elements;
//   SetDefaultButton(OK) 0x427920, SetCancelButton(Cancel) 0x427930.
//
// Differences from the original (docs/todo/known-differences.md): the
// three strings passed by value get their allocator byte from
// string_from_cstr, which leaves it as it was on the stack (an
// uninitialized frame byte); ours passes 0. The EH unwinding (funcinfo
// 0x6346c3, states 0..0xc) of a throwing member constructor is not
// mirrored.

#include "game/graphics/gfx_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
// ui/ui_text_control_constructors.cpp
std::uintptr_t __fastcall CEditControl_Construct(std::uintptr_t self, void*, RECT rect, msvc6::String text,
                                                 std::uint32_t mostDerived);
}  // namespace s3re::game

namespace s3re::game::ui {

namespace {

namespace cpd {
S3RE_CODE_CONSTANT std::uint32_t kElementConstruct = S3RE_CODE(0x00415610, CScreenElement_Construct);  // CScreenElement::CScreenElement()
S3RE_CODE_CONSTANT std::uint32_t kGuiImage = S3RE_CODE(0x005fac70, CGraphicsData_GuiImagePointer);          // CGraphicsData::GuiImagePointer(out, id)
S3RE_CODE_CONSTANT std::uint32_t kScaleRect = S3RE_CODE(0x0044c450, Lobby_ScaleBy4_44c450);         // Lobby_ScaleBy4_44c450(out, l, t, r, b)
constexpr std::uint32_t kDialogConstruct = 0x00427850;   // CDialog::CDialog(rect, background, mostDerived)
S3RE_CODE_CONSTANT std::uint32_t kStringFromCString = S3RE_CODE(0x00401a10, String_FromChars);  // std::string(const char*, n)
constexpr std::uint32_t kEditConstruct = 0x00418820;     // CEditControl::CEditControl(rect, string, mostDerived)
S3RE_CODE_CONSTANT std::uint32_t kTextConstruct = S3RE_CODE(0x0041c680, CStaticText_ConstructTextId);     // CStaticText::CStaticText_textId(&rect, id, flags)
S3RE_CODE_CONSTANT std::uint32_t kButtonConstruct = S3RE_CODE(0x0041b640, CTextButton_ConstructTextId);   // CTextButton::CTextButton_textId(&rect, id, a, b, c)
S3RE_CODE_CONSTANT std::uint32_t kSetMaxLength = S3RE_CODE(0x00418e50, CEditControl_SetMaxLength);      // CEditControl::SetMaxLength
S3RE_CODE_CONSTANT std::uint32_t kAddChild = S3RE_CODE(0x00416f10, CScreenGroup_AddChild);          // CScreenGroup::AddChild
S3RE_CODE_CONSTANT std::uint32_t kSetDefaultButton = S3RE_CODE(0x00427920, CDialog_SetDefaultButton);  // CDialog::SetDefaultButton
S3RE_CODE_CONSTANT std::uint32_t kSetCancelButton = S3RE_CODE(0x00427930, CDialog_SetCancelButton);   // CDialog::SetCancelButton
S3RE_CODE_CONSTANT std::uint32_t kOnConfirm = S3RE_CODE(0x0043c670, CCreatePlayerDialog_OnConfirm);         // CCreatePlayerDialog::OnConfirm (the functor's member)

constexpr std::int32_t kElementVbPtr = 0x4;
constexpr std::int32_t kGroupPart = 0x38;
constexpr std::int32_t kGroupVbPtr = 0x3c;
constexpr std::int32_t kOwner = 0xc0;
constexpr std::int32_t kGraphics = 0xc4;
constexpr std::int32_t kEdits[] = {0xc8, 0x158, 0x1e8};
constexpr std::int32_t kTexts[] = {0x278, 0x2bc, 0x300};
constexpr std::uint32_t kTextIds[] = {0x9006d, 0x9006e, 0x9006f};
constexpr std::int32_t kOk = 0x344;
constexpr std::int32_t kCancel = 0x3d8;
constexpr std::int32_t kOkAction = 0x37c;   // the OK button's action (functor pointer)
constexpr std::int32_t kOkFlag = 0x41c;
constexpr std::int32_t kFunctor = 0x470;
constexpr std::int32_t kElement = 0x48c;    // the virtual base
constexpr std::int32_t kVtorDispBase = 0x488;
constexpr std::int32_t kVbPtr = 4;          // the controls' vbptr
constexpr std::int32_t kEditFlagA = 0x45;   // edit +0x45 / +0x47 (bytes)
constexpr std::int32_t kEditFlagB = 0x47;
constexpr std::int32_t kSlotEnable = 6;     // the element's virtual slot 6 (1): probably enable/show
constexpr std::uint32_t kBackground = 0x2001b;
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kOkText = 0x9006b;      // raw-ok: text id
constexpr std::uint32_t kCancelText = 0x9006c;  // raw-ok: text id
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kMaxLength = 32;
constexpr std::uint32_t kAllChars = 0xffffffffu;
}  // namespace cpd

template <typename T>
T& Field(std::uintptr_t self, std::int32_t offset) {  // raw-ok: dialog fields, see the header
    return *reinterpret_cast<T*>(self + offset);
}

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, Args...);
    return reinterpret_cast<Fn>(address)(self, nullptr, args...);
}

std::uintptr_t Address(const void* p) { return reinterpret_cast<std::uintptr_t>(p); }

// The element (virtual base through the vbptr at +4) of the control at
// `offset` (0 for a null control).
std::uintptr_t Element(std::uintptr_t self, std::int32_t offset) {
    const std::uintptr_t part = self + offset;
    if (part == 0) {
        return 0;
    }
    const std::uintptr_t vbptr = part + cpd::kVbPtr;
    return vbptr + Field<std::int32_t>(Field<std::uintptr_t>(vbptr, 0), 4);
}

struct Rect {
    std::uint32_t left, top, right, bottom;
};

// ScaleBy4 into `local`; the result's rectangle (as the original copies it).
Rect Scaled(std::uintptr_t self, Rect* local, std::int32_t l, std::int32_t t, std::int32_t r, std::int32_t b) {
    const std::uint32_t result = CallThis(cpd::kScaleRect, self, Address(local), l, t, r, b);
    return *reinterpret_cast<const Rect*>(static_cast<std::uintptr_t>(result));
}

using DialogFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void*, Rect rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
using EditFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void*, Rect rect, msvc6::String text,
                                          std::uint32_t mostDerived);

}  // namespace

// Purpose: Builds the lobby's "create player" dialog: three labelled input
// lines (probably name, password and its repetition), OK (runs OnConfirm)
// and Cancel.
std::uintptr_t __fastcall CCreatePlayerDialog_Construct(std::uintptr_t self, void*, std::uintptr_t graphics,
                                                        std::uint32_t owner, std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        Field<std::uint32_t>(self, cpd::kElementVbPtr) = vbtables::kCCreatePlayerDialog;
        Field<std::uint32_t>(self, cpd::kGroupVbPtr) = vbtables::kCCreatePlayerDialog_group;
        reinterpret_cast<ui::CScreenElement*>(self + cpd::kElement)->Construct();
    }
    // 0x43bfe6..0x43c033: the dialog base with its background.
    std::uint32_t background = 0;  // the original's: the mostDerived argument's slot
    const std::uint32_t image =
        reinterpret_cast<gfx::CGraphicsData*>(graphics)->GuiImagePointer(Address(&background), cpd::kBackground);
    Rect local{};
    const Rect dialogRect = Scaled(self, &local, 50, 40, 150, 90);
    S3RE_CALL_AS(cpd::kDialogConstruct, CDialog_Construct, DialogFn)(self, nullptr, dialogRect,
                                                                     *reinterpret_cast<const std::uint32_t*>(image), 0);
    Field<std::uint32_t>(self, cpd::kOwner) = owner;
    Field<std::uint32_t>(self, cpd::kGraphics) = static_cast<std::uint32_t>(graphics);

    // 0x43c03c..0x43c15c: the three edit lines (an empty string by value each).
    static constexpr std::int32_t kEditTops[] = {45, 53, 61};
    for (int k = 0; k < 3; ++k) {
        msvc6::String text;
        std::memset(&text, 0, sizeof(text));  // the allocator byte: see the header
        CallThis(cpd::kStringFromCString, Address(&text), static_cast<std::uint32_t>(texts::kEmpty.address()),
                 cpd::kAllChars);
        const Rect rect = Scaled(self, &local, 87, kEditTops[k], 145, kEditTops[k] + 6);
        S3RE_CALL_AS(cpd::kEditConstruct, CEditControl_Construct, EditFn)(self + cpd::kEdits[k], nullptr, rect, text,
                                                                          1);
    }
    // 0x43c161..0x43c1e0: the captions.
    for (int k = 0; k < 3; ++k) {
        const std::uint32_t rect = CallThis(cpd::kScaleRect, self, Address(&local), 55, kEditTops[k], 85,
                                            kEditTops[k] + 6);
        CallThis(cpd::kTextConstruct, self + cpd::kTexts[k], rect, cpd::kTextIds[k], cpd::kTextFlags);
    }
    // 0x43c1e5..0x43c247: OK and Cancel.
    std::uint32_t rect = CallThis(cpd::kScaleRect, self, Address(&local), 120, 79, 145, 85);
    CallThis(cpd::kButtonConstruct, self + cpd::kOk, rect, cpd::kOkText, 0u, cpd::kButtonStyle, 1u);
    rect = CallThis(cpd::kScaleRect, self, Address(&local), 90, 79, 115, 85);
    CallThis(cpd::kButtonConstruct, self + cpd::kCancel, rect, cpd::kCancelText, 0u, cpd::kButtonStyle, 1u);

    // 0x43c24c..0x43c2a6: the functor, the vtables, the OK button's action.
    const std::uintptr_t functor = self + cpd::kFunctor;
    Field<std::uint32_t>(functor, 4) = static_cast<std::uint32_t>(self);
    Field<std::uint32_t>(functor, 0) = vtables::kCCreatePlayerDialog_okFunctor;
    Field<std::uint32_t>(functor, 8) = cpd::kOnConfirm;
    Field<std::uint32_t>(functor, 12) = 0;
    Field<std::uint32_t>(functor, 16) = 0;
    Field<std::uint32_t>(self, 0) = vtables::kCCreatePlayerDialog;
    Field<std::uint32_t>(self, cpd::kGroupPart) = vtables::kCCreatePlayerDialog_group;
    const std::int32_t displacement =
        Field<std::int32_t>(Field<std::uintptr_t>(self, cpd::kElementVbPtr), 4);
    Field<std::uint32_t>(self, cpd::kElementVbPtr + displacement) = vtables::kCCreatePlayerDialog_element;
    const std::int32_t displacement2 =
        Field<std::int32_t>(Field<std::uintptr_t>(self, cpd::kElementVbPtr), 4);
    Field<std::int32_t>(self, displacement2) = displacement2 - cpd::kVtorDispBase;
    Field<std::uint32_t>(self, cpd::kOkAction) = static_cast<std::uint32_t>(functor);
    Field<std::uint32_t>(self, cpd::kOkFlag) = 1;

    // 0x43c2ac..0x43c333: the edits' flags, lengths and slot 6.
    for (int k = 0; k < 3; ++k) {
        const std::uintptr_t edit = self + cpd::kEdits[k];
        Field<std::uint8_t>(edit, cpd::kEditFlagA) = 1;
        if (k != 0) {
            Field<std::uint8_t>(edit, cpd::kEditFlagB) = 1;
        }
        reinterpret_cast<ui::CEditControl*>(edit)->SetMaxLength(cpd::kMaxLength);
        const std::uintptr_t vbptr = edit + cpd::kVbPtr;
        const std::uintptr_t element = vbptr + Field<std::int32_t>(Field<std::uintptr_t>(vbptr, 0), 4);
        const auto* vtable = reinterpret_cast<const std::uint32_t*>(Field<std::uintptr_t>(element, 0));
        reinterpret_cast<std::uint32_t(__fastcall*)(std::uintptr_t, void*, std::uint32_t)>(
            vtable[cpd::kSlotEnable])(element, nullptr, 1);
    }

    // 0x43c336..0x43c40c: the children, then the default and cancel buttons.
    auto* group = reinterpret_cast<ui::CScreenGroup*>(self + cpd::kGroupPart);
    for (const std::int32_t edit : cpd::kEdits) {
        group->AddChild(reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(Element(self, edit))));
    }
    for (const std::int32_t text : cpd::kTexts) {
        group->AddChild(reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(self + text)));
    }
    group->AddChild(reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(Element(self, cpd::kOk))));
    group->AddChild(reinterpret_cast<ui::CScreenElement*>(static_cast<std::uintptr_t>(Element(self, cpd::kCancel))));
    reinterpret_cast<ui::CDialog*>(self)->SetDefaultButton(self + cpd::kOk);
    reinterpret_cast<ui::CDialog*>(self)->SetCancelButton(self + cpd::kCancel);
    return self;
}

using CreatePlayerConstructFn = std::uintptr_t(__fastcall*)(std::uintptr_t self, void* edx, std::uintptr_t graphics,
                                                            std::uint32_t owner, std::uint32_t mostDerived);

S3RE_HOOK(0x0043bf90, CCreatePlayerDialog_Construct, CreatePlayerConstructFn, Original_CCreatePlayerDialog_Construct,
          CCreatePlayerDialog_Construct);

#if S3RE_WITH_TESTS
// ---- tests (game/ui/member_test_kit.h): every callee a recording stub;
// the by-value rectangles and strings recorded by value.

namespace {

using kit::kThis;

constexpr std::size_t kGraphicsAt = 0x3000;  // the graphics object (only passed to the stub)

std::uint32_t __fastcall FakeGuiImage(std::uint32_t self, void*, std::uint32_t out, std::uint32_t id) {
    const std::uint32_t args[2] = {kit::OnStack(out) ? kit::kStackTag : kit::Normalize(out), id};
    const std::uint32_t value = kit::Record(cpd::kGuiImage, self, args, 2, false);
    *reinterpret_cast<std::uint32_t*>(out) = value;
    return out;
}

std::uint32_t __fastcall FakeScale(std::uint32_t self, void*, std::uint32_t out, std::uint32_t l, std::uint32_t t,
                                   std::uint32_t r, std::uint32_t b) {
    const std::uint32_t args[5] = {kit::OnStack(out) ? kit::kStackTag : out, l, t, r, b};
    kit::Record(cpd::kScaleRect, self, args, 5, false);
    auto* rect = reinterpret_cast<Rect*>(out);
    *rect = Rect{l * 4, t * 4, r * 4 + 1, b * 4 + 2};
    return out;
}

std::uint32_t __fastcall FakeDialog(std::uint32_t self, void*, Rect rect, std::uint32_t background,
                                    std::uint32_t mostDerived) {
    const std::uint32_t args[6] = {rect.left, rect.top, rect.right, rect.bottom, background, mostDerived};
    return kit::Record(cpd::kDialogConstruct, self, args, 6, false);
}

std::uint32_t __fastcall FakeStringFromCString(std::uint32_t self, void*, std::uint32_t text, std::uint32_t n) {
    const std::uint32_t args[2] = {text, n};
    kit::Record(cpd::kStringFromCString, self, args, 2, false);
    std::memset(reinterpret_cast<void*>(self), 0, sizeof(msvc6::String));
    return self;
}

std::uint32_t __fastcall FakeEdit(std::uint32_t self, void*, Rect rect, msvc6::String text,
                                  std::uint32_t mostDerived) {
    std::uint32_t words[4];
    std::memcpy(words, &text, sizeof(words));
    const std::uint32_t args[8] = {rect.left, rect.top,  rect.right, rect.bottom,
                                   words[0],  words[1], words[2] ^ words[3], mostDerived};
    return kit::Record(cpd::kEditConstruct, self, args, 8, false);
}

std::uint32_t __fastcall FakeText(std::uint32_t self, void*, std::uint32_t rect, std::uint32_t id,
                                  std::uint32_t flags) {
    const auto* r = reinterpret_cast<const Rect*>(rect);
    const std::uint32_t args[6] = {r->left, r->top, r->right, r->bottom, id, flags};
    return kit::Record(cpd::kTextConstruct, self, args, 6, false);
}

std::uint32_t __fastcall FakeButton(std::uint32_t self, void*, std::uint32_t rect, std::uint32_t id,
                                    std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    const auto* r = reinterpret_cast<const Rect*>(rect);
    const std::uint32_t args[8] = {r->left, r->top, r->right, r->bottom, id, a, b, c};
    return kit::Record(cpd::kButtonConstruct, self, args, 8, false);
}

void Setup(test::Rng& r, std::uint8_t* b) {
    // The element's vbtable: in the buffer (displacement 0x488) or the class's own.
    if (r.Chance(1, 2)) {
        kit::VbPtr(b, kThis + cpd::kElementVbPtr, cpd::kVtorDispBase, 0);
    } else {
        kit::Put(b, kThis + cpd::kElementVbPtr, vbtables::kCCreatePlayerDialog);
    }
    kit::FakeObject(b, kThis + cpd::kElement);
    std::size_t slot = 1;
    for (const std::int32_t control : {cpd::kEdits[0], cpd::kEdits[1], cpd::kEdits[2], cpd::kOk, cpd::kCancel}) {
        kit::VbPtr(b, kThis + control + cpd::kVbPtr, 0x50 + 4 * static_cast<std::int32_t>(r.Below(4)), slot++);
    }
}

int CompareConstruct(test::Context& ctx, CreatePlayerConstructFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<cpd::kElementConstruct, 0>()
        .This<cpd::kSetMaxLength, 1>()
        .This<cpd::kAddChild, 1>()
        .This<cpd::kSetDefaultButton, 1>()
        .This<cpd::kSetCancelButton, 1>();
    struct Patch {
        std::uint32_t address;
        const void* fake;
    };
    const Patch patches[] = {
        {cpd::kGuiImage, reinterpret_cast<const void*>(&FakeGuiImage)},
        {cpd::kScaleRect, reinterpret_cast<const void*>(&FakeScale)},
        {cpd::kDialogConstruct, reinterpret_cast<const void*>(&FakeDialog)},
        {cpd::kStringFromCString, reinterpret_cast<const void*>(&FakeStringFromCString)},
        {cpd::kEditConstruct, reinterpret_cast<const void*>(&FakeEdit)},
        {cpd::kTextConstruct, reinterpret_cast<const void*>(&FakeText)},
        {cpd::kButtonConstruct, reinterpret_cast<const void*>(&FakeButton)},
    };
    for (const Patch& p : patches) {
        test::PatchJump(p.address, p.fake);
    }
    auto run = [](CreatePlayerConstructFn fn) {
        return [fn](std::uintptr_t base, test::Rng& r) {
            const std::uint32_t owner = r.Next32();
            const std::uint32_t mostDerived = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
            return static_cast<std::uint32_t>(fn(base + kThis, nullptr, base + kGraphicsAt, owner, mostDerived));
        };
    };
    const bool ok = kit::Compare(ctx, "CreatePlayerDialog", cases, Setup, run(Original_CCreatePlayerDialog_Construct),
                                 run(ours));
    for (auto it = std::rbegin(patches); it != std::rend(patches); ++it) {
        test::UnpatchJump(it->address);
    }
    return ok ? 0 : 1;
}

// Wrong: the Cancel button is also the default button.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uintptr_t graphics, std::uint32_t owner,
                                         std::uint32_t mostDerived) {
    CCreatePlayerDialog_Construct(self, edx, graphics, owner, mostDerived);
    CallThis(cpd::kSetDefaultButton, self, self + cpd::kCancel);
    return self;
}

}  // namespace

S3RE_TEST(LobbyCreatePlayerDialog_MatchOriginal) {
    CompareConstruct(ctx, &CCreatePlayerDialog_Construct, 1000);
}

S3RE_TEST(LobbyCreatePlayerDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareConstruct(probe, &WrongConstruct, 100) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

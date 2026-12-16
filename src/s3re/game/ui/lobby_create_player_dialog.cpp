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

#include "game/ui/dialog_construct_kit.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/dialog_builder.h"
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

namespace s3re::game::ui {

namespace {

namespace cpd {
S3RE_CODE_CONSTANT std::uint32_t kOnConfirm = S3RE_CODE(0x0043c670, CCreatePlayerDialog_OnConfirm);         // CCreatePlayerDialog::OnConfirm (the functor's member)
constexpr std::uint32_t kTextIds[] = {0x9006d, 0x9006e, 0x9006f};
constexpr std::uint32_t kBackground = 0x2001b;
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kOkText = 0x9006b;      // raw-ok: text id
constexpr std::uint32_t kCancelText = 0x9006c;  // raw-ok: text id
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kMaxLength = 32;
constexpr std::uint32_t kAllChars = 0xffffffffu;
}  // namespace cpd

}  // namespace

// Purpose: Builds the lobby's "create player" dialog: three labelled input
// lines (name, password and its repetition), OK (runs OnConfirm) and
// Cancel.
s3re::game::CCreatePlayerDialog* __fastcall CCreatePlayerDialog_Construct(CCreatePlayerDialog* dialog, void*, gfx::CGraphicsData* graphics,
                                                        std::uint32_t owner, std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        build::StartMostDerived(dialog, vbtables::kCCreatePlayerDialog, vbtables::kCCreatePlayerDialog_group);
    }
    // 0x43bfe6..0x43c033: the dialog base with its background.
    RECT local{};
    const std::uint32_t background = build::GuiImage(graphics, cpd::kBackground);
    dialog->ui::CDialog::Construct(*build::ScaledRect(&local, 50, 40, 150, 90), background, 0);
    dialog->owner = owner;
    dialog->graphics = graphics;

    ui::WithElement<ui::CEditControl>* const edits[] = {&dialog->name_edit, &dialog->password_edit,
                                                        &dialog->repeat_edit};
    ui::CStaticText* const captions[] = {&dialog->name_caption, &dialog->password_caption, &dialog->repeat_caption};
    static constexpr std::uint32_t kTops[] = {45, 53, 61};
    // 0x43c03c..0x43c15c: the three edit lines (an empty string by value each).
    for (int k = 0; k < 3; ++k) {
        msvc6::String text{};  // the allocator byte: see the header
        text.FromChars(texts::kEmpty.c_str(), cpd::kAllChars);
        build::ConstructEdit(edits[k], *build::ScaledRect(&local, 87, kTops[k], 145, kTops[k] + 6), text);
    }
    // 0x43c161..0x43c1e0: the captions.
    for (int k = 0; k < 3; ++k) {
        captions[k]->ConstructTextId(build::ScaledRect(&local, 55, kTops[k], 85, kTops[k] + 6), cpd::kTextIds[k],
                                     cpd::kTextFlags);
    }
    // 0x43c1e5..0x43c247: OK and Cancel.
    dialog->ok_button.ConstructTextId(build::ScaledRect(&local, 120, 79, 145, 85), cpd::kOkText, 0, cpd::kButtonStyle,
                                      1);
    dialog->cancel_button.ConstructTextId(build::ScaledRect(&local, 90, 79, 115, 85), cpd::kCancelText, 0,
                                          cpd::kButtonStyle, 1);

    // 0x43c24c..0x43c2a6: the functor, the vtables, the OK button's action.
    dialog->ok_functor.Bind(vtables::kCCreatePlayerDialog_okFunctor, dialog, cpd::kOnConfirm);
    StoreOwnVtables(dialog, vtables::kCCreatePlayerDialog, vtables::kCCreatePlayerDialog_group,
                        vtables::kCCreatePlayerDialog_element);
    dialog->ok_button.click_functor = &dialog->ok_functor;
    dialog->cancel_button.command_id = 1;

    // 0x43c2ac..0x43c333: the edits' flags and lengths.
    for (auto* const edit : edits) {
        edit->ascii_only = 1;
        if (edit != &dialog->name_edit) {
            edit->password = 1;
        }
        edit->SetMaxLength(cpd::kMaxLength);
        edit->Element()->Virtual().SetFlag1F(1);
    }

    // 0x43c336..0x43c40c: the children, then the default and cancel buttons.
    for (auto* const edit : edits) {
        dialog->AddChild(edit->Element());
    }
    for (ui::CStaticText* const caption : captions) {
        dialog->AddChild(caption);
    }
    dialog->AddChild(dialog->ok_button.Element());
    dialog->AddChild(dialog->cancel_button.Element());
    dialog->SetDefaultButton(build::Address(&dialog->ok_button));
    dialog->SetCancelButton(build::Address(&dialog->cancel_button));
    return dialog;
}

using CreatePlayerConstructFn = s3re::game::CCreatePlayerDialog*(__fastcall*)(s3re::game::CCreatePlayerDialog* self, void* edx, gfx::CGraphicsData* graphics,
                                                            std::uint32_t owner, std::uint32_t mostDerived);

S3RE_HOOK(0x0043bf90, CCreatePlayerDialog_Construct, CreatePlayerConstructFn, Original_CCreatePlayerDialog_Construct,
          CCreatePlayerDialog_Construct);

#if S3RE_WITH_TESTS
// ---- tests (game/ui/member_test_kit.h): every callee a recording stub;
// the by-value rectangles and strings recorded by value.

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
constexpr std::int32_t kElementVbPtr = 0x4;
constexpr std::int32_t kEdits[] = {0xc8, 0x158, 0x1e8};
constexpr std::int32_t kOk = 0x344;
constexpr std::int32_t kCancel = 0x3d8;
constexpr std::int32_t kElement = 0x48c;    // the virtual base
constexpr std::int32_t kVtorDispBase = 0x488;
constexpr std::int32_t kVbPtr = 4;          // the controls' vbptr
}  // namespace cpd

template <typename... Args>
std::uint32_t CallThis(std::uint32_t address, std::uintptr_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

struct Rect {
    std::uint32_t left, top, right, bottom;
};

using kit::kThis;

constexpr std::size_t kGraphicsAt = 0x3000;  // the graphics object (only passed to the stub)

std::uint32_t __fastcall FakeGuiImage(std::uint32_t self, void*, std::uint32_t out, std::uint32_t id) {
    const std::uint32_t args[2] = {kit::OnStack(out) ? kit::kStackTag : kit::Normalize(out), id};
    const std::uint32_t value = kit::Record(cpd::kGuiImage, self, args, 2, false);
    *reinterpret_cast<std::uint32_t*>(out) = value;
    return out;
}

std::uint32_t __fastcall FakeScale(std::uint32_t, void*, std::uint32_t out, std::uint32_t l, std::uint32_t t,
                                   std::uint32_t r, std::uint32_t b) {
    const std::uint32_t args[5] = {kit::OnStack(out) ? kit::kStackTag : out, l, t, r, b};
    kit::Record(cpd::kScaleRect, 0, args, 5, false);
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
            return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(fn(reinterpret_cast<s3re::game::CCreatePlayerDialog*>(base + kThis), nullptr, reinterpret_cast<s3re::game::gfx::CGraphicsData*>(base + kGraphicsAt), owner, mostDerived)));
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
std::uintptr_t __fastcall WrongConstruct(CCreatePlayerDialog* self, void* edx, gfx::CGraphicsData* graphics, std::uint32_t owner,
                                         std::uint32_t mostDerived) {
    CCreatePlayerDialog_Construct(self, edx, graphics, owner, mostDerived);
    CallThis(cpd::kSetDefaultButton, reinterpret_cast<std::uintptr_t>(self), reinterpret_cast<std::uintptr_t>(self) + cpd::kCancel);
    return reinterpret_cast<std::uintptr_t>(self);
}

}  // namespace

S3RE_TEST(LobbyCreatePlayerDialog_MatchOriginal) {
    CompareConstruct(ctx, &CCreatePlayerDialog_Construct, 1000);
}

S3RE_TEST(LobbyCreatePlayerDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareConstruct(probe, test::AnyFunction(&WrongConstruct), 100) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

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
// Difference from the original (docs/todo/known-differences.md): the
// labels take their allocator byte from the low byte of their rectangle's
// address (ui_static_text.cpp), a stack address here; never read.
//
// Unwinding (funcinfo 0x6346c3, states 0..0xc): the members built so far, the CDialog
// part and, most derived, the element, as the C++ compiler does for ours.

#include "game/call.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/virtual_base.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kNameText = 0x9006d;  // raw-ok: text id
constexpr std::uint32_t kPasswordText = 0x9006e;  // raw-ok: text id
constexpr std::uint32_t kRepeatText = 0x9006f;  // raw-ok: text id
constexpr std::uint32_t kOkText = 0x9006b;      // raw-ok: text id
constexpr std::uint32_t kCancelText = 0x9006c;  // raw-ok: text id
constexpr std::uint32_t kBackground = 0x2001b;
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kButtonGfx = 0x20001;
constexpr std::uint32_t kMaxLength = 32;
constexpr std::uint32_t kCancelResult = 1;

}  // namespace

CCreatePlayerDialog::CCreatePlayerDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCCreatePlayerDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCCreatePlayerDialog))),
      CDialog(Scaled(50, 40, 150, 90), ui::build::GuiImage(graphicsData, kBackground)),
      owner(drawThread),
      graphics(graphicsData),
      name_edit(Scaled(87, 45, 145, 51), &kNoCaption),
      password_edit(Scaled(87, 53, 145, 59), &kNoCaption),
      repeat_edit(Scaled(87, 61, 145, 67), &kNoCaption),
      name_caption(Place{Scaled(55, 45, 85, 51)}, kNameText, kTextFlags),
      password_caption(Place{Scaled(55, 53, 85, 59)}, kPasswordText, kTextFlags),
      repeat_caption(Place{Scaled(55, 61, 85, 67)}, kRepeatText, kTextFlags),
      ok_button(Place{Scaled(120, 79, 145, 85)}, kOkText, 0, kButtonGfx),
      cancel_button(Place{Scaled(90, 79, 115, 85)}, kCancelText, 0, kButtonGfx),
      ok_functor(this, S3RE_CALL(0x0043c670, CCreatePlayerDialog_OnConfirm)) {
    S3RE_PART_FUNCTION(CCreatePlayerDialog_ConstructPart, 20);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCCreatePlayerDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCCreatePlayerDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCCreatePlayerDialog_element);
    ok_button.click_functor = &ok_functor;
    cancel_button.command_id = kCancelResult;
    password_edit.password = 1;
    repeat_edit.password = 1;
    for (ui::CEditControl* const edit : {&name_edit, &password_edit, &repeat_edit}) {
        edit->ascii_only = 1;
        edit->SetMaxLength(kMaxLength);
        edit->Element()->SetFlag1F(1);
    }

    // 0x43c336: the children.
    CScreenGroup::AddChild(name_edit.Element());
    CScreenGroup::AddChild(password_edit.Element());
    CScreenGroup::AddChild(repeat_edit.Element());
    CScreenGroup::AddChild(&name_caption);
    CScreenGroup::AddChild(&password_caption);
    CScreenGroup::AddChild(&repeat_caption);
    CScreenGroup::AddChild(ok_button.Element());
    CScreenGroup::AddChild(cancel_button.Element());
    SetDefaultButton(&ok_button);
    SetCancelButton(&cancel_button);
}

}  // namespace s3re::game

namespace s3re::game::ui {

extern "C" CCreatePlayerDialog* __fastcall CCreatePlayerDialog_ConstructPart(CCreatePlayerDialog* self, S3RE_PART_EDX(void* edx)
                                                                             gfx::CGraphicsData* graphics,
                                                                             menus::CDrawThread* owner,
                                                                             std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the lobby's "create player" dialog: three labelled input
// lines (name, password and its repetition), OK (runs OnConfirm) and
// Cancel.
s3re::game::CCreatePlayerDialog* __fastcall CCreatePlayerDialog_Construct(CCreatePlayerDialog* dialog, void*,
                                                                          gfx::CGraphicsData* graphics,
                                                                          s3re::game::menus::CDrawThread* owner,
                                                                          std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CCreatePlayerDialog_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphics, owner, mostDerived);
    });
}

S3RE_HOOK(0x0043bf90, CCreatePlayerDialog_Construct, decltype(&CCreatePlayerDialog_Construct), Original_CCreatePlayerDialog_Construct,
          CCreatePlayerDialog_Construct);

#if S3RE_WITH_TESTS
namespace {

namespace kit = ui::kit;

constexpr std::size_t kGraphics = 0x0100;  // the graphics data (only passed on)

void Compare(test::Context& ctx, decltype(&CCreatePlayerDialog_Construct) ours, int cases) {
    const auto with = [](decltype(&CCreatePlayerDialog_Construct) fn) {
        return [fn](CCreatePlayerDialog* dialog, test::Rng&, std::uint32_t mostDerived) {
            const std::uintptr_t base = kit::Current().base;
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(base + kGraphics),
                      reinterpret_cast<menus::CDrawThread*>(base + kGraphics + 0x10), mostDerived);
        };
    };
    kit::CompareDialogConstructors<CCreatePlayerDialog>(
        ctx, "CCreatePlayerDialog", cases, 50, vbtables::kCCreatePlayerDialog, vbtables::kCCreatePlayerDialog_group,
        with(Original_CCreatePlayerDialog_Construct), with(ours),
        [](CCreatePlayerDialog* dialog) {
            for (CStaticText* const caption :
                 {&dialog->name_caption, &dialog->password_caption, &dialog->repeat_caption}) {
                caption->text.allocator = 0;  // a stack byte, see above
            }
        });
}

// Wrong: the Cancel button is also the default button.
CCreatePlayerDialog* __fastcall WrongConstruct(CCreatePlayerDialog* self, void* edx, gfx::CGraphicsData* graphics,
                                               menus::CDrawThread* owner, std::uint32_t mostDerived) {
    CCreatePlayerDialog* const result = CCreatePlayerDialog_Construct(self, edx, graphics, owner, mostDerived);
    self->SetDefaultButton(&self->cancel_button);
    return result;
}

}  // namespace

S3RE_TEST(LobbyCreatePlayerDialog_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CCreatePlayerDialog_Construct, 1000);
    S3RE_EXPECT(kit::g_dialogsThrown > 100);
}

S3RE_TEST(LobbyCreatePlayerDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

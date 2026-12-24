// Menus::priv::CCreateGroupDialog::CCreateGroupDialog (0x0043d9a0;
// Dirk\LobbyDialogs.cpp, r20-part1). thiscall (graphics, owner,
// mostDerived) ret 0xc. EAX = this. The lobby's "create group" dialog:
// three edit lines with captions and three buttons.
//
//   most derived: vbptrs +4 = 0x656f5c, +0x3c = 0x656f54, the virtual base
//     CScreenElement() 0x415610 at +0x534;
//   CDialog(ScaleBy4(50, 40, 150, 90), background GuiImagePointer(0x2001a)
//     0x5fac70 (its result written into the mostDerived argument's slot),
//     not most derived) 0x427850;
//   +0xc0 owner, +0xc4 graphics;
//   three CEditControls 0x418820 (rect by value, "" by value through
//     string(const char*, -1) 0x401a10, most derived 1) at +0xc8
//     ScaleBy4(87, 45, 145, 51), +0x158 (87, 53, 145, 59), +0x1e8 (87, 61,
//     145, 67);
//   three captions CStaticText(&rect, const string& text, 0x24) 0x41c3e0 at
//     +0x278 ScaleBy4(55, 45, 85, 51), +0x2bc (55, 53, 85, 59), +0x300 (55,
//     61, 85, 67), their texts 0x90024..0x90026 (TextAddress 0x5faaa0 (id,
//     -1)) in a local string (empty when there is none; the original
//     copies through two temporaries sharing one buffer), destroyed after
//     (the destructor inlined: _Split 0x4020a0, erase, _Tidy(true));
//   three CTextButtons 0x41b640 (&rect, id, 0, 0x20001, 1): +0x344
//     ScaleBy4(120, 79, 145, 85) 0x90021, +0x3d8 (90, 79, 115, 85)
//     0x90022, +0x46c (55, 79, 80, 85) 0x90023;
//   member functors (vtable 0x656f50): +0x500 {this, 0x43e510}, +0x518
//     {this, 0x43e770}; the vtables (+0 0x656f48, +0x38 0x656f3c, the
//     element 0x656eb8), the vtordisp (displacement - 0x530);
//   the actions: +0x37c (the first button) = &functor 0x500, +0x4a4 (the
//     third) = &functor 0x518; +0x41c = 1 (the second button); +0x10d = 1
//     (the first edit);
//   SetMaxLength 0x418e50 20, 50, 30 and each edit's element slot 6 (1);
//   AddChild 0x416f10: the first two edits' elements, the first two
//     captions, the three buttons' elements (the third edit and caption are
//     not added, as in the original);
//   SetDefaultButton(+0x344) 0x427920, SetCancelButton(+0x3d8) 0x427930.
//
// Difference from the original (docs/todo/known-differences.md): the captions'
// strings take their allocator byte from the low byte of a stack address
// (ours 0; never read).
//
// Unwinding (funcinfo 0x634a99, states 0..0x1f): the members built so far, the CDialog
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

constexpr std::uint32_t kNameText = 0x90024;  // raw-ok: text id
constexpr std::uint32_t kDescriptionText = 0x90025;  // raw-ok: text id
constexpr std::uint32_t kPasswordText = 0x90026;  // raw-ok: text id
constexpr std::uint32_t kOkText = 0x90021;  // raw-ok: text id
constexpr std::uint32_t kCancelText = 0x90022;  // raw-ok: text id
constexpr std::uint32_t kThirdText = 0x90023;  // raw-ok: text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kBackground = 0x2001a;
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kButtonGfx = 0x20001;
constexpr std::uint32_t kNameLength = 20;
constexpr std::uint32_t kDescriptionLength = 50;
constexpr std::uint32_t kPasswordLength = 30;
constexpr std::uint32_t kCancelResult = 1;

void LimitLength(ui::CEditControl& edit, std::uint32_t length) {
    edit.SetMaxLength(length);
    edit.Element()->SetFlag1F(1);
}

}  // namespace

CCreateGroupDialog::CCreateGroupDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread)
    : CScreenElement(
          (S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCCreateGroupDialog_group),
           S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCCreateGroupDialog))),
      CDialog(Scaled(50, 40, 150, 90), ui::build::GuiImage(graphicsData, kBackground)),
      owner(drawThread),
      graphics(graphicsData),
      name_edit(Scaled(87, 45, 145, 51), &kNoCaption),
      description_edit(Scaled(87, 53, 145, 59), &kNoCaption),
      password_edit(Scaled(87, 61, 145, 67), &kNoCaption),
      name_caption(Place{Scaled(55, 45, 85, 51)}, TextCopy(graphics->TextAddress(kNameText, kAnyVariant)).get(),
                   kTextFlags),
      description_caption(Place{Scaled(55, 53, 85, 59)},
                          TextCopy(graphics->TextAddress(kDescriptionText, kAnyVariant)).get(), kTextFlags),
      password_caption(Place{Scaled(55, 61, 85, 67)}, TextCopy(graphics->TextAddress(kPasswordText, kAnyVariant)).get(),
                       kTextFlags),
      ok_button(Place{Scaled(120, 79, 145, 85)}, kOkText, 0, kButtonGfx),
      cancel_button(Place{Scaled(90, 79, 115, 85)}, kCancelText, 0, kButtonGfx),
      third_button(Place{Scaled(55, 79, 80, 85)}, kThirdText, 0, kButtonGfx),
      ok_functor(this, S3RE_CALL(0x0043e510, CCreateGroupDialog_OnConfirm)),
      third_functor(this, S3RE_CALL(0x0043e770, CCreateGroupDialog_OnThirdButton)) {
    S3RE_PART_FUNCTION(CCreateGroupDialog_ConstructPart, 20);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCCreateGroupDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCCreateGroupDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCCreateGroupDialog_element);
    third_button.click_functor = &third_functor;
    ok_button.click_functor = &ok_functor;
    cancel_button.command_id = kCancelResult;
    name_edit.ascii_only = 1;
    LimitLength(name_edit, kNameLength);
    LimitLength(description_edit, kDescriptionLength);
    LimitLength(password_edit, kPasswordLength);

    // 0x43e1c7: the children (the password's edit and caption are not among
    // them, as in the original).
    CScreenGroup::AddChild(name_edit.Element());
    CScreenGroup::AddChild(description_edit.Element());
    CScreenGroup::AddChild(&name_caption);
    CScreenGroup::AddChild(&description_caption);
    CScreenGroup::AddChild(ok_button.Element());
    CScreenGroup::AddChild(cancel_button.Element());
    CScreenGroup::AddChild(third_button.Element());
    SetDefaultButton(&ok_button);
    SetCancelButton(&cancel_button);
}

}  // namespace s3re::game

namespace s3re::game::ui {

extern "C" CCreateGroupDialog* __fastcall CCreateGroupDialog_ConstructPart(CCreateGroupDialog* self, S3RE_PART_EDX(void* edx)
                                                                           gfx::CGraphicsData* graphics,
                                                                           menus::CDrawThread* owner,
                                                                           std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the lobby's "create group" dialog: input lines for the
// group's name and description (and its password on the larger view) and
// three buttons: OK, Cancel and the one that switches to the larger view.
s3re::game::CCreateGroupDialog* __fastcall CCreateGroupDialog_Construct(CCreateGroupDialog* dialog, void*,
                                                                        gfx::CGraphicsData* graphics,
                                                                        s3re::game::menus::CDrawThread* owner,
                                                                        std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CCreateGroupDialog_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphics, owner, mostDerived);
    });
}

S3RE_HOOK(0x0043d9a0, CCreateGroupDialog_Construct, decltype(&CCreateGroupDialog_Construct), Original_CCreateGroupDialog_Construct,
          CCreateGroupDialog_Construct);

#if S3RE_WITH_TESTS
namespace {

namespace kit = ui::kit;

constexpr std::size_t kGraphics = 0x0100;  // the graphics data (only passed on)

void Compare(test::Context& ctx, decltype(&CCreateGroupDialog_Construct) ours, int cases) {
    const auto with = [](decltype(&CCreateGroupDialog_Construct) fn) {
        return [fn](CCreateGroupDialog* dialog, test::Rng&, std::uint32_t mostDerived) {
            const std::uintptr_t base = kit::Current().base;
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(base + kGraphics),
                      reinterpret_cast<menus::CDrawThread*>(base + kGraphics + 0x10), mostDerived);
        };
    };
    // The captions' allocator bytes: copies of the strings', see above.
    const auto normalize = [](CCreateGroupDialog* dialog) {
        for (CStaticText* const caption :
             {&dialog->name_caption, &dialog->description_caption, &dialog->password_caption}) {
            caption->text.allocator = 0;
        }
    };
    kit::CompareDialogConstructors<CCreateGroupDialog>(
        ctx, "CCreateGroupDialog", cases, 60, vbtables::kCCreateGroupDialog, vbtables::kCCreateGroupDialog_group,
        with(Original_CCreateGroupDialog_Construct), with(ours), normalize);
}

// Wrong: the third caption is added to the group too.
CCreateGroupDialog* __fastcall WrongConstruct(CCreateGroupDialog* self, void* edx, gfx::CGraphicsData* graphics,
                                              menus::CDrawThread* owner, std::uint32_t mostDerived) {
    CCreateGroupDialog* const result = CCreateGroupDialog_Construct(self, edx, graphics, owner, mostDerived);
    self->CScreenGroup::AddChild(&self->password_caption);
    return result;
}

}  // namespace

S3RE_TEST(LobbyCreateGroupDialog_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CCreateGroupDialog_Construct, 1000);
    S3RE_EXPECT(kit::g_dialogsThrown > 100);
}

S3RE_TEST(LobbyCreateGroupDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui

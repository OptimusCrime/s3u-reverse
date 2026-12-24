// Menus::priv::CBriefingDialog::CBriefingDialog (0x00479de0;
// Dirk\netdialogs.cpp, r19-part4). thiscall (graphicsData, drawThread,
// text, title, mostDerived) ret 0x14. EAX = this.
//
//   most derived: vbptrs +4 = 0x657db8, +0x3c = 0x657db0, the virtual base
//     CScreenElement() 0x415610 at +0xaa4 (EH state 0);
//   CDialog(rect {0, 0, 800, 600}, background, not most derived) 0x427850,
//     the background CGraphicsData::GuiImagePointer 0x5fac70 (on
//     graphicsData; (&result, 0x20008), the result in the argument slot of
//     mostDerived in the original, a local in ours) (state 1);
//   +0xc4 = graphicsData, +0xc0 = drawThread;
//   two CTextViews 0x420510 at +0xc8 (rect ScaleBy4(21, 15, 175, 72), 1, 1;
//     state 2) and +0x520 (rect ScaleBy4(83, 83, 175, 135), 0, 1; state 3),
//     the rects from Lobby_ScaleBy4 0x44c450 on the dialog into locals;
//   two CTextButtons (text id) 0x41b640 at +0x974 (ScaleBy4(170, 139, 195,
//     145), text 0x900d1, 0, 0x20001, 1; state 4) and +0xa08 (ScaleBy4(140,
//     139, 165, 145), text 0x900d2, 0, 0x20001, 1; state 5);
//   the vtables (+0 0x657dac, +0x38 0x657da0, the element 0x657d1c) and the
//     vtordisp before the element (displacement - 0xaa0);
//   each text view: SetText 0x420890 (text / title), ScrollTo(0) 0x420d60,
//     then its element's virtual slot 6 (+0x18) with 1;
//   +0xa4c = 1 and +0x9b8 = 2 (the two buttons' +0x44, probably their
//     dialog results);
//   the group part's AddChild 0x416f10 with the elements of text view 1,
//     text view 2, button +0xa08, button +0x974 (each null for a null
//     member, which can't happen); SetDefaultButton(+0x974) 0x427920,
//     SetCancelButton(+0xa08) 0x427930.
// Unwinding (funcinfo 0x6775c8): the members in reverse order, the CDialog
// part and (most derived) the element, as the C++ compiler does for ours.

#include "game/ui/screen_dialogs_layout.h"
#include "game/call.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kOkResult = 2;
constexpr std::uint32_t kBackResult = 1;
constexpr std::uint32_t kBackgroundImage = 0x20008;
constexpr std::uint32_t kOkText = 0x900d1;    // raw-ok: a text id
constexpr std::uint32_t kBackText = 0x900d2;  // raw-ok: a text id
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr RECT kScreen{0, 0, 800, 600};

namespace build = ui::build;

// A text view's text, scrolled to the top, transparent.
void FillView(ui::CTextView& view, const msvc6::String* text) {
    view.SetText(text);
    view.ScrollTo(0);
    view.Element()->SetFlag1F(1);
}

}  // namespace

CBriefingDialog::CBriefingDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                 const msvc6::String* text, const msvc6::String* title)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCBriefingDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCBriefingDialog))),
      CDialog(kScreen, build::GuiImage(graphicsData, kBackgroundImage)),
      draw_thread(drawThread),
      graphics(graphicsData),
      text_view(Place{Scaled(21, 15, 175, 72)}, 1),
      title_view(Place{Scaled(83, 83, 175, 135)}, 0),
      ok_button(Place{Scaled(170, 139, 195, 145)}, kOkText, 0, kButtonStyle),
      back_button(Place{Scaled(140, 139, 165, 145)}, kBackText, 0, kButtonStyle) {
    S3RE_PART_FUNCTION(CBriefingDialog_ConstructPart, 28);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCBriefingDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCBriefingDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCBriefingDialog_element);
    FillView(text_view, text);
    FillView(title_view, title);
    back_button.command_id = kBackResult;
    ok_button.command_id = kOkResult;
    CScreenGroup::AddChild(text_view.Element());
    CScreenGroup::AddChild(title_view.Element());
    CScreenGroup::AddChild(back_button.Element());
    CScreenGroup::AddChild(ok_button.Element());
    SetDefaultButton(&ok_button);
    SetCancelButton(&back_button);
}

extern "C" CBriefingDialog* __fastcall CBriefingDialog_ConstructPart(CBriefingDialog* self, S3RE_PART_EDX(void* edx)
                                                                     gfx::CGraphicsData* graphicsData,
                                                                     menus::CDrawThread* drawThread,
                                                                     const msvc6::String* text,
                                                                     const msvc6::String* title,
                                                                     std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the mission briefing screen: the briefing text and its
// title in two text views over the briefing background, with two buttons
// (start and back, probably).
s3re::game::CBriefingDialog* __fastcall CBriefingDialog_Construct(CBriefingDialog* dialog, void*, gfx::CGraphicsData* graphicsData,
                                                    menus::CDrawThread* drawThread, const msvc6::String* text,
                                                    const msvc6::String* title, std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CBriefingDialog_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphicsData, drawThread, text, title, mostDerived);
    });
}

S3RE_HOOK(0x00479de0, CBriefingDialog_Construct, decltype(&CBriefingDialog_Construct), Original_CBriefingDialog_Construct,
          CBriefingDialog_Construct);

#if S3RE_WITH_TESTS
namespace {

namespace kit = ui::kit;

constexpr std::size_t kGraphics = 0x0100;  // these two are only passed on
constexpr std::size_t kThread = 0x0110;
constexpr std::size_t kText = 0x0120;  // the two strings; their texts in kit::MakeString's slots 0 and 1
constexpr std::size_t kTitle = 0x0140;

void Compare(test::Context& ctx, decltype(&CBriefingDialog_Construct) ours, int cases) {
    const auto with = [](decltype(&CBriefingDialog_Construct) fn) {
        return [fn](CBriefingDialog* dialog, test::Rng& r, std::uint32_t mostDerived) {
            const std::uintptr_t base = kit::Current().base;
            auto* const buffer = reinterpret_cast<std::uint8_t*>(base);
            auto* const text = reinterpret_cast<msvc6::String*>(base + kText);
            auto* const title = reinterpret_cast<msvc6::String*>(base + kTitle);
            kit::MakeString(r, buffer, *text, 0);
            kit::MakeString(r, buffer, *title, 1);
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(base + kGraphics),
                      reinterpret_cast<menus::CDrawThread*>(base + kThread), text, title, mostDerived);
        };
    };
    kit::CompareDialogConstructors<CBriefingDialog>(
        ctx, "CBriefingDialog", cases, 60, vbtables::kCBriefingDialog, vbtables::kCBriefingDialog_group,
        with(Original_CBriefingDialog_Construct), with(ours), [](CBriefingDialog*) {});
}

// Wrong: the two button results swapped.
CBriefingDialog* __fastcall WrongConstruct(CBriefingDialog* self, void* edx, gfx::CGraphicsData* graphicsData,
                                           menus::CDrawThread* drawThread, const msvc6::String* text,
                                           const msvc6::String* title, std::uint32_t mostDerived) {
    CBriefingDialog* const result =
        CBriefingDialog_Construct(self, edx, graphicsData, drawThread, text, title, mostDerived);
    self->back_button.command_id = kOkResult;
    self->ok_button.command_id = kBackResult;
    return result;
}

}  // namespace

S3RE_TEST(CBriefingDialog_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CBriefingDialog_Construct, 400);
    S3RE_EXPECT(kit::g_dialogsThrown > 40);
}

S3RE_TEST(CBriefingDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

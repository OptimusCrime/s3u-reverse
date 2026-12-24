// Menus::priv::CLoadGameDialog::CLoadGameDialog (0x0047a320;
// Dirk\netdialogs.cpp, r20-part4). thiscall (graphicsData, drawThread,
// mostDerived) ret 0xc. EAX = this.
//
//   most derived: vbptrs +4 = 0x657e90, +0x3c = 0x657e88, the virtual base
//     CScreenElement() 0x415610 at +0x914 (EH state 0 with the base flag);
//   CDialog(ScaleBy4(0, 0, 200, 150), background, 0) 0x427850, the
//     background CGraphicsData::GuiImagePointer 0x5fac70 (0x20012) on
//     graphicsData (the result in mostDerived's argument slot in the
//     original, a local in ours); +0xc4 = graphicsData, +0xc0 = drawThread
//     (state 1);
//   three inlined Watcom vectors, capacity 10, grow 5: +0xc8
//     WCValOrderedVector<String> (16-byte elements; states 2/3), +0xe4
//     WCValOrderedVector<GameChunkDescription> (0x120; states 4/5), +0x100
//     WCValOrderedVector<int> (4; states 6/7); +0x11c (campaign tab) = 0;
//   CListView +0x120 (ScaleBy4(50, 25, 150, 135), 4, -1, 1) 0x423540
//     (state 8); CTextButton +0x6dc (ScaleBy4(170, 139, 195, 145), 0x900d6,
//     0, 0x20001, 1) 0x41b640 (9); CStaticText +0x770 (ScaleBy4(78, 7, 130,
//     13), 0x900e8, 0x24) 0x41c680 (10); CTextButtons +0x7b4 "Saved Games"
//     (ScaleBy4(160, 25, 185, 31), 0x90125, 1, 0x20001, 1; 11) and +0x848
//     "Campaigns" (ScaleBy4(160, 35, 185, 41), 0x90124, 1, ...; 12);
//   functors: +0x8e0 CSelectFunctor<CLoadGameDialog> (OnEntryChosen
//     0x47a860), +0x8f8 CDefaultFunctor<CLoadGameDialog> (OnTabButton
//     0x47a7d0), each {vtable, this, member pointer, 0, 0};
//   the vtables (+0 0x657e54, +0x38 0x657e48, element 0x657dc4) and the
//     vtordisp (displacement - 0x910);
//   +0x720 = 1 (button +0x6dc's result); the list's columns 0x900e5 and
//     0x900e6 (AddColumnWithTextId(id, 0, 200, 0, 0) 0x423d30), its tooltip
//     0x9010e (0x418330), its select functor +0x1d4 = +0x8e0, its element's
//     slot 6 (+0x18) with 1; the static text SetFontType(7) 0x41ca60 and
//     SetFormat(0x25) 0x41ca50; both tab buttons' functors (+0x7ec, +0x880)
//     = +0x8f8; SetChecked 0x41aa20 +0x7b4 (!campaign), +0x848 (campaign);
//   AddChild 0x416f10 on the group part: the elements of +0x7b4 and
//     +0x848, the static text +0x770 itself (not its element), the
//     elements of the list and of +0x6dc; then FillList 0x47a7b0.
// The SetChecked arguments are bytes (`sete al` / `mov cl`) whose upper
// bytes are register leftovers; SetChecked reads only the low byte, ours
// passes 0 above it.
// Unwinding (funcinfo 0x677618): the members in reverse order (a vector
// whose block's allocation throws: its bare base), the CDialog part and
// (most derived) the element, as the C++ compiler does for ours.

#include "game/ui/load_game_dialog_methods.h"
#include "game/call.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/virtual_base.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>

namespace s3re::game {

namespace {

namespace build = ui::build;

constexpr std::uint32_t kBackgroundImage = 0x20012;
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kLoadText = 0x900d6;          // raw-ok: a text id
constexpr std::uint32_t kTitleText = 0x900e8;         // raw-ok: a text id
constexpr std::uint32_t kSavedGamesText = 0x90125;    // raw-ok: a text id
constexpr std::uint32_t kCampaignsText = 0x90124;     // raw-ok: a text id
constexpr std::uint32_t kNameColumnText = 0x900e5;    // raw-ok: a text id
constexpr std::uint32_t kSecondColumnText = 0x900e6;  // raw-ok: a text id
constexpr std::uint32_t kListTooltip = 0x9010e;       // raw-ok: a text id
constexpr std::uint32_t kLoadResult = 1;
constexpr std::uint32_t kTitleFont = 0x24;
constexpr std::uint32_t kListFlags = 4;
constexpr std::uint32_t kDefaultLineHeight = 0xffffffffu;

}  // namespace

CLoadGameDialog::CLoadGameDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCLoadGameDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCLoadGameDialog))),
      CDialog(Scaled(0, 0, 200, 150), build::GuiImage(graphicsData, kBackgroundImage)),
      draw_thread(drawThread),
      graphics(graphicsData),
      campaign_tab(0),
      list(Place{Scaled(50, 25, 150, 135)}, kListFlags, kDefaultLineHeight),
      load_button(Place{Scaled(170, 139, 195, 145)}, kLoadText, 0, kButtonStyle),
      title(Place{Scaled(78, 7, 130, 13)}, kTitleText, kTitleFont),
      saved_games_button(Place{Scaled(160, 25, 185, 31)}, kSavedGamesText, 1, kButtonStyle),
      campaigns_button(Place{Scaled(160, 35, 185, 41)}, kCampaignsText, 1, kButtonStyle),
      select_functor(this, S3RE_CALL(0x0047a860, CLoadGameDialog_OnEntryChosen)),
      tab_functor(this, S3RE_CALL(0x0047a7d0, CLoadGameDialog_OnTabButton)) {
    S3RE_PART_FUNCTION(CLoadGameDialog_ConstructPart, 20);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCLoadGameDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCLoadGameDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCLoadGameDialog_element);
    load_button.command_id = kLoadResult;
    list.AddColumnWithTextId(kNameColumnText, 0, 200, 0, 0);
    list.AddColumnWithTextId(kSecondColumnText, 0, 200, 0, 0);
    list.SetTooltipTextId(kListTooltip);
    list.selection_listener = &select_functor;
    list.Element()->SetFlag1F(1);
    title.SetFontType(7);
    title.SetFormat(0x25);
    saved_games_button.click_functor = &tab_functor;
    campaigns_button.click_functor = &tab_functor;
    saved_games_button.SetChecked(campaign_tab == 0 ? 1 : 0);
    campaigns_button.SetChecked(campaign_tab);
    CScreenGroup::AddChild(saved_games_button.Element());
    CScreenGroup::AddChild(campaigns_button.Element());
    CScreenGroup::AddChild(&title);
    CScreenGroup::AddChild(list.Element());
    CScreenGroup::AddChild(load_button.Element());
    FillList();
}

extern "C" CLoadGameDialog* __fastcall CLoadGameDialog_ConstructPart(CLoadGameDialog* self, S3RE_PART_EDX(void* edx)
                                                                     gfx::CGraphicsData* graphicsData,
                                                                     menus::CDrawThread* drawThread,
                                                                     std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the "load game" screen: a list of savegames or campaigns
// with two tab buttons to switch between them and a load button.
CLoadGameDialog* __fastcall CLoadGameDialog_Construct(CLoadGameDialog* dialog, void*, gfx::CGraphicsData* graphicsData,
                                                      menus::CDrawThread* drawThread, std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CLoadGameDialog_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphicsData, drawThread, mostDerived);
    });
}

S3RE_HOOK(0x0047a320, CLoadGameDialog_Construct, decltype(&CLoadGameDialog_Construct), Original_CLoadGameDialog_Construct,
          CLoadGameDialog_Construct);

#if S3RE_WITH_TESTS
namespace {

namespace kit = ui::kit;

constexpr std::size_t kGraphics = 0x0100;  // the graphics data and the draw thread (only passed on)

void Compare(test::Context& ctx, decltype(&CLoadGameDialog_Construct) ours, int cases) {
    kit::Stubs stubs;
    stubs.This<0x00423d30, 5>()   // CListView::AddColumnWithTextId
        .This<0x0047a7b0, 0>();   // CLoadGameDialog::FillList
    const auto with = [](decltype(&CLoadGameDialog_Construct) fn) {
        return [fn](CLoadGameDialog* dialog, test::Rng& r, std::uint32_t mostDerived) {
            // Now and then no memory for the block of one of the vectors.
            static constexpr std::uint32_t kBlocks[] = {10 * sizeof(msvc6::String), 10 * sizeof(int),
                                                        10 * sizeof(fileformats::SaveHeaderChunk)};
            if (r.Chance(1, 3)) {
                kit::g_dialogRun.failingSize = kBlocks[r.Below(3)];
            }
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(kit::Current().base + kGraphics),
                      reinterpret_cast<menus::CDrawThread*>(kit::Current().base + kGraphics + 0x10), mostDerived);
        };
    };
    kit::CompareDialogConstructors<CLoadGameDialog>(
        ctx, "CLoadGameDialog", cases, 40, vbtables::kCLoadGameDialog, vbtables::kCLoadGameDialog_group,
        with(Original_CLoadGameDialog_Construct), with(ours),
        [](CLoadGameDialog* dialog) { dialog->title.text.allocator = 0; });  // the low byte of a stack address
}

// Wrong: the load button's result 2 instead of 1.
CLoadGameDialog* __fastcall WrongConstruct(CLoadGameDialog* self, void* edx, gfx::CGraphicsData* graphicsData,
                                           menus::CDrawThread* drawThread, std::uint32_t mostDerived) {
    CLoadGameDialog* const result = CLoadGameDialog_Construct(self, edx, graphicsData, drawThread, mostDerived);
    self->load_button.command_id = 2;
    return result;
}

}  // namespace

S3RE_TEST(LoadGameDialogConstruct_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CLoadGameDialog_Construct, 1000);
    S3RE_EXPECT(kit::g_dialogsThrown > 100);
}

S3RE_TEST(LoadGameDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

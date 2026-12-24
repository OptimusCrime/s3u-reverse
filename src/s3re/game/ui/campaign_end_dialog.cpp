// Menus::priv::CCampaignEndDialog::CCampaignEndDialog (0x00476d60;
// Dirk\netdialogs.cpp, wip/r18-part4). thiscall (a, b, picture,
// mostDerived) ret 0x10; a and b are not read. EAX = this.
//
//   most derived: vbptrs +4 = 0x657bb8, +0x3c = 0x657bb0, the virtual base
//     CScreenElement() 0x415610 at +0x158 (EH state 0);
//   CDialog(rect {0, 0, 800, 600}, background 0, not most derived) 0x427850
//     (state 1);
//   CStaticImage(&rect {0, 0, 800, 600}, g_campaignEndPictures[picture / 8])
//     0x41d7a0 at +0xc0 (signed division; state 2);
//   CButton(rect {0, 0, 800, 600}, toggle 0, most derived 1) 0x41a830 at
//     +0xe4 (state 3): one button over the whole screen;
//   the vtables (+0 0x657bac, +0x38 0x657ba0, the element 0x657b1c) and the
//     vtordisp before the element (displacement - 0x154);
//   +0x128 = 2; SetCancelButton / SetDefaultButton (0x427930 / 0x427920)
//     with the button; the group part's AddChild (0x416f10) with the image,
//     then with the button's element (its vbptr +4, entry [1]; null for a
//     null button, which can't happen).
// Unwinding (funcinfo 0x676ff0): state 3 ~CButton (vbase destructor
// 0x476ef0 on +0xe4), 2 ~CStaticImage (0x41d9b0 on +0xc0), 1 ~CDialog
// (0x42a0a0 on +0xc4), 0 with the base built ~CScreenElement (0x4156b0 on
// +0x158). Ours does the same in a __finally.

#include "game/ui/screen_dialogs_layout.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/virtual_base.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kCloseResult = 2;
constexpr std::int32_t kPictureStep = 8;
constexpr RECT kScreen{0, 0, 800, 600};

}  // namespace

CCampaignEndDialog::CCampaignEndDialog(gfx::CGraphicsData* /*graphicsData*/, menus::CDrawThread* /*drawThread*/,
                                       std::int32_t pictureNumber)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCCampaignEndDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCCampaignEndDialog))),
      CDialog(kScreen, gfx::GfxDword{}),
      picture(&kScreen, static_cast<std::uint32_t>(g_campaignEndPictures.get()[pictureNumber / kPictureStep])),
      close_button(kScreen, 0) {
    S3RE_PART_FUNCTION(CCampaignEndDialog_ConstructPart, 24);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCCampaignEndDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCCampaignEndDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCCampaignEndDialog_element);
    close_button.command_id = kCloseResult;
    SetCancelButton(&close_button);
    SetDefaultButton(&close_button);
    CScreenGroup::AddChild(&picture);
    CScreenGroup::AddChild(close_button.Element());
}

extern "C" CCampaignEndDialog* __fastcall CCampaignEndDialog_ConstructPart(
    CCampaignEndDialog* self, S3RE_PART_EDX(void* edx) gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
    std::int32_t picture, std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the screen shown when a campaign is finished: a full-screen
// picture (chosen by `picture` / 8) covered by one invisible button that
// closes the dialog.
s3re::game::CCampaignEndDialog* __fastcall CCampaignEndDialog_Construct(
    CCampaignEndDialog* dialog, void*, gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
    std::int32_t picture, std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CCampaignEndDialog_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphicsData, drawThread, picture, mostDerived);
    });
}

S3RE_HOOK(0x00476d60, CCampaignEndDialog_Construct, decltype(&CCampaignEndDialog_Construct),
          Original_CCampaignEndDialog_Construct, CCampaignEndDialog_Construct);

#if S3RE_WITH_TESTS
namespace {

namespace kit = ui::kit;

void Compare(test::Context& ctx, decltype(&CCampaignEndDialog_Construct) ours, int cases) {
    const auto with = [](decltype(&CCampaignEndDialog_Construct) fn) {
        return [fn](CCampaignEndDialog* dialog, test::Rng& r, std::uint32_t mostDerived) {
            return fn(dialog, nullptr, nullptr, nullptr, r.Range(-7, 63), mostDerived);
        };
    };
    kit::CompareDialogConstructors<CCampaignEndDialog>(
        ctx, "CCampaignEndDialog", cases, 8, vbtables::kCCampaignEndDialog, vbtables::kCCampaignEndDialog_group,
        with(Original_CCampaignEndDialog_Construct), with(ours), [](CCampaignEndDialog*) {});
}

// Wrong: the button's result not 2.
CCampaignEndDialog* __fastcall WrongConstruct(CCampaignEndDialog* self, void* edx, gfx::CGraphicsData* a,
                                              menus::CDrawThread* b, std::int32_t picture, std::uint32_t mostDerived) {
    CCampaignEndDialog* const result = CCampaignEndDialog_Construct(self, edx, a, b, picture, mostDerived);
    self->close_button.command_id = 3;
    return result;
}

}  // namespace

S3RE_TEST(CCampaignEndDialog_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CCampaignEndDialog_Construct, 400);
    S3RE_EXPECT(kit::g_dialogsThrown > 40);
}

S3RE_TEST(CCampaignEndDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

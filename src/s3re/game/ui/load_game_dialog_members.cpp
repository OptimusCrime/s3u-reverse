// Members of the load game dialog (Dirk\netdialogs.cpp; wip/netdialogs-r16).
// thiscall.
//
// Menus::priv::CLoadGameDialog::FillList (0x0047a7b0): fills the list for
//   the active tab: the campaign tab (+0x11c set) jumps to FillCampaignList
//   0x47ad90, otherwise to FillSaveGameList 0x47b1d0 (both thiscall without
//   arguments). EAX = theirs.

#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

constexpr std::uintptr_t kFillCampaignList = 0x0047ad90;  // CLoadGameDialog::FillCampaignList
constexpr std::uintptr_t kFillSaveGameList = 0x0047b1d0;  // CLoadGameDialog::FillSaveGameList

#pragma pack(push, 1)
struct LoadGameDialogFields {
    std::uint8_t unk000[0x11c];
    std::uint8_t campaignTab;  // 0x11c: the campaign tab is active
};
#pragma pack(pop)
static_assert(offsetof(LoadGameDialogFields, campaignTab) == 0x11c);

}  // namespace

// Purpose: Fills the load game dialog's list with the campaigns or the
// savegames, whichever tab is active.
std::uint32_t __fastcall LoadGameDialog_FillList(std::uintptr_t self, void*) {
    const auto* dialog = reinterpret_cast<const LoadGameDialogFields*>(self);
    const std::uintptr_t fill = dialog->campaignTab != 0 ? kFillCampaignList : kFillSaveGameList;
    return reinterpret_cast<Member0>(fill)(self, nullptr);
}

S3RE_HOOK(0x0047a7b0, LoadGameDialog_FillList, Member0, Original_LoadGameDialog_FillList, LoadGameDialog_FillList);

// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the dialog at kThis in a random buffer,
// the tab flag 0, 1 or random; both fill members recording stubs.
// Compared: EAX, the calls, the buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;

void Setup(test::Rng& r, std::uint8_t* b) {
    b[kit::kThis + 0x11c] = r.Chance(1, 2) ? 0 : r.Chance(1, 2) ? 1 : static_cast<std::uint8_t>(r.Next32());
}

void Compare(test::Context& ctx, Member0 ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kFillCampaignList, 0>().This<kFillSaveGameList, 0>();
    kit::Compare(
        ctx, "FillList", cases, Setup,
        [&](std::uintptr_t base, test::Rng&) { return Original_LoadGameDialog_FillList(base + kit::kThis, nullptr); },
        [&](std::uintptr_t base, test::Rng&) { return ours(base + kit::kThis, nullptr); });
}

// Wrong: the flag's lowest bit only.
std::uint32_t __fastcall WrongFillList(std::uintptr_t self, void*) {
    const std::uintptr_t fill = (reinterpret_cast<const LoadGameDialogFields*>(self)->campaignTab & 1) != 0
                                    ? kFillCampaignList
                                    : kFillSaveGameList;
    return reinterpret_cast<Member0>(fill)(self, nullptr);
}

}  // namespace

S3RE_TEST(LoadGameDialogMembers_MatchOriginal) {
    Compare(ctx, &LoadGameDialog_FillList, 200);
}

S3RE_TEST(LoadGameDialogMembers_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongFillList, 200);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game

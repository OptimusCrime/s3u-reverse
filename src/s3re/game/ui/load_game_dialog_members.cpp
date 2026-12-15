// Members of the load game dialog (Dirk\netdialogs.cpp; wip/netdialogs-r16).
// thiscall.
//
// Menus::priv::CLoadGameDialog::FillList (0x0047a7b0): fills the list for
//   the active tab: the campaign tab (+0x11c set) jumps to FillCampaignList
//   0x47ad90, otherwise to FillSaveGameList 0x47b1d0 (both thiscall without
//   arguments). EAX = theirs.
// Menus::priv::CLoadGameDialog::OnTabButton (0x0047a7d0, netdialogs-r17):
//   (sender) ret 4, the CDefaultFunctor of the two tab buttons. Only for a
//   sender that is a CButton (dynamic_cast from CScreenElement) and is
//   checked (CButton::IsChecked 0x41a9a0): +0x11c = (sender is the
//   Campaigns button +0x848, compared as its CScreenElement virtual base),
//   the Saved Games button +0x7b4 gets SetChecked(!campaign), the
//   Campaigns button SetChecked(campaign) (0x41aa20), then FillList.
//   EAX = IsChecked's EAX (0) or FillList's. The original builds the first
//   SetChecked argument with `sete dl`, the rest of EDX left over from
//   IsChecked; SetChecked reads only the low byte (a bool).

#include "game/call.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/ui_control_fields.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_rtti.cpp
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const msvc6::rtti::TypeDescriptor* srcType,
                               const msvc6::rtti::TypeDescriptor* targetType, std::int32_t isReference);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/load_game_dialog_members.cpp
std::uint32_t __fastcall LoadGameDialog_FillList(std::uintptr_t self, void*);
// ui/ui_dialog_setters.cpp
std::uint8_t __fastcall CButton_IsChecked(std::uintptr_t self, void*);

namespace {

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);

S3RE_CODE_CONSTANT std::uintptr_t kFillCampaignList = S3RE_CODE(0x0047ad90, CLoadGameDialog_FillCampaignList);  // CLoadGameDialog::FillCampaignList
S3RE_CODE_CONSTANT std::uintptr_t kFillSaveGameList = S3RE_CODE(0x0047b1d0, CLoadGameDialog_FillSaveGameList);  // CLoadGameDialog::FillSaveGameList
constexpr std::uintptr_t kFillList = 0x0047a7b0;          // CLoadGameDialog::FillList (ours)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;       // __RTDynamicCast (CRT, cdecl)
constexpr std::uintptr_t kButtonIsChecked = 0x0041a9a0;   // CButton::IsChecked (ours)
constexpr std::uintptr_t kButtonSetChecked = 0x0041aa20;  // CButton::SetChecked (ours)

using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t argument);

#pragma pack(push, 1)
struct LoadGameDialogFields {
    std::uint8_t unk000[0x11c];
    std::uint8_t campaignTab;  // 0x11c: the campaign tab is active
    std::uint8_t unk11d[0x7b4 - 0x11d];
    std::uint8_t savedGamesButton[0x848 - 0x7b4];  // 0x7b4: CButton "Saved Games"
    std::uint8_t campaignsButton[4];               // 0x848: CButton "Campaigns"
    const std::int32_t* campaignsVbptr;            // 0x84c: its vbtable (entry [1]: the CScreenElement base)
};
#pragma pack(pop)
static_assert(offsetof(LoadGameDialogFields, campaignTab) == 0x11c);
static_assert(offsetof(LoadGameDialogFields, savedGamesButton) == 0x7b4);
static_assert(offsetof(LoadGameDialogFields, campaignsButton) == 0x848);
static_assert(offsetof(LoadGameDialogFields, campaignsVbptr) == 0x84c);

}  // namespace

// Purpose: Fills the load game dialog's list with the campaigns or the
// savegames, whichever tab is active.
std::uint32_t __fastcall LoadGameDialog_FillList(std::uintptr_t self, void*) {
    const auto* dialog = reinterpret_cast<const LoadGameDialogFields*>(self);
    const std::uintptr_t fill = dialog->campaignTab != 0 ? kFillCampaignList : kFillSaveGameList;
    return reinterpret_cast<Member0>(fill)(self, nullptr);
}

S3RE_HOOK(0x0047a7b0, LoadGameDialog_FillList, Member0, Original_LoadGameDialog_FillList, LoadGameDialog_FillList);

namespace {

// The CScreenElement virtual base of the Campaigns button (null for a null
// button, which cannot happen: the original's check of the member address).
std::uintptr_t CampaignsElement(std::uintptr_t self) {
    auto* dialog = reinterpret_cast<LoadGameDialogFields*>(self);
    const auto button = reinterpret_cast<std::uintptr_t>(dialog->campaignsButton);
    if (button == 0) {
        return 0;
    }
    return reinterpret_cast<std::uintptr_t>(&dialog->campaignsVbptr) + dialog->campaignsVbptr[1];
}

}  // namespace

// Purpose: Switches the load game dialog between its "Saved Games" and
// "Campaigns" tabs when one of the tab buttons is pressed.
std::uint32_t __fastcall LoadGameDialog_OnTabButton(std::uintptr_t self, void*, std::uintptr_t sender) {
    auto* dialog = reinterpret_cast<LoadGameDialogFields*>(self);
    const std::uintptr_t button = reinterpret_cast<std::uintptr_t>(S3RE_CALL(kDynamicCast, msvc6::Rtti_DynamicCast)(
        reinterpret_cast<void*>(sender), 0,
        reinterpret_cast<const msvc6::rtti::TypeDescriptor*>(type_descriptor::kCScreenElement),
        reinterpret_cast<const msvc6::rtti::TypeDescriptor*>(type_descriptor::kCButton), 0));
    const std::uint32_t checked = S3RE_CALL_AS(kButtonIsChecked, CButton_IsChecked, Member0)(button, nullptr);
    if (static_cast<std::uint8_t>(checked) == 0) {
        return checked;
    }
    dialog->campaignTab = sender == CampaignsElement(self) ? 1 : 0;
    S3RE_CALL(kButtonSetChecked, CButton_SetChecked)(reinterpret_cast<ButtonFields*>(dialog->savedGamesButton), nullptr,
                                                     dialog->campaignTab == 0 ? 1 : 0);
    S3RE_CALL(kButtonSetChecked, CButton_SetChecked)(reinterpret_cast<ButtonFields*>(dialog->campaignsButton), nullptr,
                                                     dialog->campaignTab);
    return S3RE_CALL(kFillList, LoadGameDialog_FillList)(self, nullptr);
}

S3RE_HOOK(0x0047a7d0, LoadGameDialog_OnTabButton, Member1, Original_LoadGameDialog_OnTabButton,
          LoadGameDialog_OnTabButton);

#if S3RE_WITH_TESTS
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


// OnTabButton: the dialog's Campaigns button with a vbptr leading into the
// buffer; the sender that element, another buffer address or random.
// Stubs: the cast (returns a hash: random button), IsChecked (a hash: its
// low byte decides), SetChecked recording only its argument's low byte
// (see the header), FillList.
std::uint32_t __fastcall SetCheckedStub(std::uint32_t self, void*, std::uint32_t checked) {
    const std::uint32_t values[1] = {checked & 0xffu};
    return kit::Record(static_cast<std::uint32_t>(kButtonSetChecked), self, values, 1);
}

std::uint32_t IsCheckedEffect(const kit::Call& call, const std::uint32_t*) {
    // Alternates checked / not checked with the case (via `this`).
    return (call.self & 0x10) != 0 ? 0x12345600u : 0x12345601u;
}

void SetupTab(test::Rng& r, std::uint8_t* b) {
    kit::VbPtr(b, kit::kThis + 0x84c, -0x200 + static_cast<std::int32_t>(r.Below(64)) * 4, 0);
}

std::uint32_t TabSender(std::uintptr_t base, test::Rng& args) {
    const std::uint32_t pick = args.Below(3);
    if (pick == 0) {
        const auto* vbtable = *reinterpret_cast<const std::int32_t* const*>(base + kit::kThis + 0x84c);
        return static_cast<std::uint32_t>(base + kit::kThis + 0x84c + vbtable[1]);
    }
    return pick == 1 ? static_cast<std::uint32_t>(base + args.Below(kit::kBytes)) : args.Next32();
}

std::uintptr_t __cdecl CastStub(std::uint32_t object, std::uint32_t delta, std::uint32_t source, std::uint32_t target,
                                std::uint32_t reference) {
    const std::uint32_t values[5] = {object, delta, source, target, reference};
    kit::Record(static_cast<std::uint32_t>(kDynamicCast), 0, values, 5, false);
    // A "button" inside the buffer whose bit 4 varies with the sender.
    return kit::Current().base + 0x100 + (object & 0x30);
}

void CompareTab(test::Context& ctx, Member1 ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kFillList, 0>().This<kButtonIsChecked, 0>();
    test::ScopedJump setChecked(kButtonSetChecked, reinterpret_cast<const void*>(&SetCheckedStub));
    test::ScopedJump cast(kDynamicCast, reinterpret_cast<const void*>(&CastStub));
    kit::Compare(
        ctx, "OnTabButton", cases, SetupTab,
        [&](std::uintptr_t base, test::Rng& args) {
            return Original_LoadGameDialog_OnTabButton(base + kit::kThis, nullptr, TabSender(base, args));
        },
        [&](std::uintptr_t base, test::Rng& args) { return ours(base + kit::kThis, nullptr, TabSender(base, args)); },
        0xffffffffu, [](const kit::Call& call, const std::uint32_t* raw) -> std::uint32_t {
            if (call.callee == kButtonIsChecked) {
                return IsCheckedEffect(call, raw);
            }
            return call.callee * 7 + call.self;
        });
}

// Wrong: the tab flag inverted.
std::uint32_t __fastcall WrongOnTabButton(std::uintptr_t self, void*, std::uintptr_t sender) {
    const std::uint32_t eax = LoadGameDialog_OnTabButton(self, nullptr, sender);
    reinterpret_cast<LoadGameDialogFields*>(self)->campaignTab ^= 1;
    return eax;
}

}  // namespace

S3RE_TEST(LoadGameDialogMembers_MatchOriginal) {
    Compare(ctx, &LoadGameDialog_FillList, 200);
    CompareTab(ctx, &LoadGameDialog_OnTabButton, 400);
}

S3RE_TEST(LoadGameDialogMembers_TabComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareTab(probe, &WrongOnTabButton, 200);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(LoadGameDialogMembers_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongFillList, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

// Menus::priv::CCampaignDialog::CCampaignDialog (0x00478b90;
// Dirk\netdialogs.cpp, r20-part4). thiscall (graphicsData, drawThread,
// mission, mostDerived) ret 0x10. EAX = this.
//
//   most derived: vbptrs +4 = 0x657d10, +0x3c = 0x657d08, the virtual base
//     CScreenElement() 0x415610 at +0xaec (EH state 0 with the base flag);
//   CDialog({0, 0, 800, 600}, background, 0), the background
//     GuiImagePointer (0x20008) on graphicsData; +0xc0 = drawThread, +0xc4
//     = graphicsData, +0xc8 = mission (state 1);
//   CTextView +0xd0 (ScaleBy4(21, 15, 175, 72), 1, 1) 0x420510 (2),
//     CTextView +0x528 (ScaleBy4(83, 83, 175, 135), 0, 1) (3), CStaticFrame
//     +0x97c (ScaleBy4(20, 87, 80, 127), -1, -1) 0x41d960 (4), CTextButtons
//     +0x9a4 (ScaleBy4(170, 139, 195, 145), 0x900d1, 0, 0x20001, 1; 5) and
//     +0xa38 (ScaleBy4(140, 139, 165, 145), 0x900d2, ...; 6);
//   the functor +0xad0 CDefaultFunctor<CCampaignDialog> (OnStartMission
//     0x479a30); the vtables (+0 0x657cfc, +0x38 0x657cf0, element
//     0x657c6c), vtordisp displacement - 0xae8;
//   each text view gets the mission's text (g_missionBriefingTexts /
//     g_missionSecondTexts; missions 24..47 with the variant
//     GameConfig::Dword28 0x4120a0, the others -1) through
//     CGraphicsData::TextAddress 0x5faaa0 into a local string (allocator
//     byte: the mission's low byte) built as string(string(chars)) inlined
//     (two different inlinings, see below), SetText 0x420890, the string
//     destroyed, then ScrollTo(0) 0x420d60 and its element's slot 6 (1);
//   the frame SetFrame 0x41d9c0: missions 24..47 (0x3c0001, n - 24),
//     48..71 (0x300003, n - 48), others (0x2002d, n);
//   +0xa7c = 1 (button +0xa38's result), +0x9dc = +0xad0 (button +0x9a4's
//     functor); AddChild 0x416f10: the elements of the two text views, the
//     frame itself, the elements of +0xa38 and +0x9a4; SetDefaultButton
//     (+0x9a4), SetCancelButton(+0xa38);
//   missions 0..23 and 48..71: PromptForCD 0x497040 (on +0xc0;
//     GameConfig::CampaignMissionCD 0x413bf0); unless its path is "" (compare
//     0x40a140 (0, len, "", 0)): PlayBriefingAudio 0x4977c0 with
//     GameConfig::PathString 0x412b00 (PathIndexForFileKind 0x414050 of the
//     CD) + g_missionBriefingAudio[n] (ConcatChars2 0x437480);
//   GameConfig::SetCampaignId 0x413f20 (id, 1) for every mission of the
//     mission's group up to it: missions below 48 in groups of 8 ((n / 8) * 8
//     + i for i = 0..n % 8), the others in groups of 12 (12 * ((n - 48) / 12
//     + 4) + i for i = 0..n % 12), C division and remainder.
// The local strings' allocator bytes (the mission's low byte, or what an
// argument slot holds at the time) are never read; ours are 0.
// Unwinding (funcinfo 0x677338): the local strings, the members in reverse
// order, the CDialog part and (most derived) the element, as the C++ compiler
// does for ours.

#include "game/ui/campaign_dialog_methods.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/string.cpp
String* __fastcall String_ConcatChars2(String* self, const String* left, const char* right);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/briefing_audio.cpp
void __stdcall Menus_PlayBriefingAudio(const msvc6::String* file);

namespace {

namespace build = ui::build;

constexpr std::uint32_t kBackgroundImage = 0x20008;
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kStartText = 0x900d1;  // raw-ok: a text id
constexpr std::uint32_t kBackText = 0x900d2;   // raw-ok: a text id
constexpr std::uint32_t kBackResult = 1;
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kNoPicture = 0xffffffffu;
constexpr std::int32_t kGroupSize = 24;             // missions per campaign group (0..23, 24..47, 48..71)
constexpr std::uint32_t kFramePictureA = 0x3c0001;  // raw-ok: a picture id
constexpr std::uint32_t kFramePictureB = 0x300003;  // raw-ok: a picture id
constexpr std::uint32_t kFramePictureOther = 0x2002d;
constexpr RECT kScreen{0, 0, 800, 600};

// Whether the mission belongs to the `group`-th 24 missions.
bool InGroup(std::int32_t mission, std::int32_t group) {
    return mission >= group * kGroupSize && mission < (group + 1) * kGroupSize;
}

// One text view's text, scrolled to the top, transparent. The missions
// 24..47 have the text in the configured variant.
void FillView(CCampaignDialog* dialog, ui::CTextView& view, std::uint32_t textId) {
    const std::uint32_t variant = InGroup(dialog->mission, 1) ? g_config.get().Dword28() : kAnyVariant;
    view.SetText(TextCopy(dialog->graphics->TextAddress(textId, variant)).get());
    view.ScrollTo(0);
    view.Element()->SetFlag1F(1);
}

// 0x4792c3: the campaign's picture.
void SetPicture(ui::CStaticFrame& frame, std::int32_t mission) {
    if (InGroup(mission, 1)) {
        frame.SetFrame(kFramePictureA, static_cast<std::uint32_t>(mission - kGroupSize));
    } else if (InGroup(mission, 2)) {
        frame.SetFrame(kFramePictureB, static_cast<std::uint32_t>(mission - 2 * kGroupSize));
    } else {
        frame.SetFrame(kFramePictureOther, static_cast<std::uint32_t>(mission));
    }
}

// Asks for the CD with the mission's files; whether it is there.
bool HaveCD(CCampaignDialog* dialog) {
    const std::uint32_t cd = g_config.get().CampaignMissionCD(dialog->mission);
    StringResult found;
    const msvc6::String* const path = dialog->draw_thread->PromptForCD(found.out(), cd, 1);
    const char* const empty = texts::kEmpty.c_str();
    return path->CompareChars(0, path->len, empty, msvc6::detail::Length(empty)) != 0;
}

// 0x4793cb / 0x479569: the CD, then the spoken briefing.
void PlayBriefing(CCampaignDialog* dialog) {
    if (!HaveCD(dialog)) {
        return;
    }
    GameConfig& config = g_config.get();
    const auto kind = static_cast<std::int32_t>(config.CampaignMissionCD(dialog->mission));
    const auto index = static_cast<std::uint32_t>(config.PathIndexForFileKind(kind));
    StringResult folder;
    StringResult file;
    S3RE_CALL(0x00437480, msvc6::String_ConcatChars2)
    (file.out(), config.PathString(folder.out(), index), (&g_missionBriefingAudio.get()[0])[dialog->mission]);
    S3RE_CALL(0x004977c0, Menus_PlayBriefingAudio)(file.get());
}

// 0x479719: the missions of the mission's group up to it: groups of 8 below
// mission 48, of 12 from there on.
void AddCampaignMissions(const CCampaignDialog* dialog) {
    GameConfig& config = g_config.get();
    if (dialog->mission < 2 * kGroupSize) {
        for (std::int32_t i = 0; i <= dialog->mission % 8; ++i) {
            config.SetCampaignId(dialog->mission / 8 * 8 + i, 1);
        }
    } else {
        for (std::int32_t i = 0; i <= dialog->mission % 12; ++i) {
            config.SetCampaignId(12 * ((dialog->mission - 48) / 12 + 4) + i, 1);
        }
    }
}

}  // namespace

CCampaignDialog::CCampaignDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread, std::int32_t number)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCCampaignDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCCampaignDialog))),
      CDialog(kScreen, build::GuiImage(graphicsData, kBackgroundImage)),
      draw_thread(drawThread),
      graphics(graphicsData),
      mission(number),
      briefing_view(Place{Scaled(21, 15, 175, 72)}, 1),
      goals_view(Place{Scaled(83, 83, 175, 135)}, 0),
      frame(Place{Scaled(20, 87, 80, 127)}, kNoPicture, kNoPicture),
      start_button(Place{Scaled(170, 139, 195, 145)}, kStartText, 0, kButtonStyle),
      back_button(Place{Scaled(140, 139, 165, 145)}, kBackText, 0, kButtonStyle),
      start_functor(this, S3RE_CALL(0x00479a30, CCampaignDialog_OnStartMission)) {
    S3RE_PART_FUNCTION(CCampaignDialog_ConstructPart, 24);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCCampaignDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCCampaignDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCCampaignDialog_element);
    FillView(this, briefing_view, (&g_missionBriefingTexts.get()[0])[mission]);
    FillView(this, goals_view, (&g_missionSecondTexts.get()[0])[mission]);
    SetPicture(frame, mission);
    back_button.command_id = kBackResult;
    start_button.click_functor = &start_functor;
    CScreenGroup::AddChild(briefing_view.Element());
    CScreenGroup::AddChild(goals_view.Element());
    CScreenGroup::AddChild(&frame);
    CScreenGroup::AddChild(back_button.Element());
    CScreenGroup::AddChild(start_button.Element());
    SetDefaultButton(&start_button);
    SetCancelButton(&back_button);
    if (InGroup(mission, 0)) {
        PlayBriefing(this);
    }
    if (InGroup(mission, 2)) {
        PlayBriefing(this);
    }
    AddCampaignMissions(this);
}

extern "C" CCampaignDialog* __fastcall CCampaignDialog_ConstructPart(CCampaignDialog* self, S3RE_PART_EDX(void* edx)
                                                                     gfx::CGraphicsData* graphicsData,
                                                                     menus::CDrawThread* drawThread,
                                                                     std::int32_t mission,
                                                                     std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the screen before a campaign mission: its briefing and a
// second text, a picture of the campaign, start and back buttons; asks
// for the mission's CD and plays the spoken briefing, and marks the
// missions of the group up to this one as available (probably).
s3re::game::CCampaignDialog* __fastcall CCampaignDialog_Construct(CCampaignDialog* dialog, void*, gfx::CGraphicsData* graphicsData,
                                                    menus::CDrawThread* drawThread, std::int32_t mission,
                                                    std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CCampaignDialog_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphicsData, drawThread, mission, mostDerived);
    });
}

S3RE_HOOK(0x00478b90, CCampaignDialog_Construct, decltype(&CCampaignDialog_Construct), Original_CCampaignDialog_Construct,
          CCampaignDialog_Construct);

#if S3RE_WITH_TESTS
namespace {

namespace kit = ui::kit;

constexpr std::size_t kGraphics = 0x0100;  // the graphics data and the draw thread (only passed on)

// A path made by a callee: now and then empty.
msvc6::String* MakePath(msvc6::String* out, std::uint32_t value) {
    static const char* const kPaths[] = {"", "D:", "D:/A folder with a longer name/", ""};
    *out = msvc6::String{};
    out->AssignText(kPaths[value % 4]);
    return out;
}
msvc6::String* __fastcall PromptStub(std::uint32_t self, void*, msvc6::String* out, std::uint32_t cd, std::uint32_t c) {
    const std::uint32_t values[2] = {cd, c};
    return MakePath(out, kit::Record(0x00497040, self, values, 2, false));
}
msvc6::String* __fastcall PathStub(std::uint32_t self, void*, msvc6::String* out, std::uint32_t index) {
    return MakePath(out, kit::Record(0x00412b00, self, &index, 1, false));
}
void __stdcall PlayStub(const msvc6::String* file) { kit::RecordText(0x004977c0, 0, *file); }

void Compare(test::Context& ctx, decltype(&CCampaignDialog_Construct) ours, int cases) {
    kit::Stubs stubs;
    stubs.This<0x004120a0, 0>()   // GameConfig::Dword28
        .This<0x00413bf0, 1>()    // GameConfig::CampaignMissionCD
        .This<0x00414050, 1>()    // GameConfig::PathIndexForFileKind
        .This<0x00413f20, 2>();   // GameConfig::SetCampaignId
    const test::ScopedJump prompt(0x00497040, reinterpret_cast<const void*>(&PromptStub));
    const test::ScopedJump path(0x00412b00, reinterpret_cast<const void*>(&PathStub));
    const test::ScopedJump play(0x004977c0, reinterpret_cast<const void*>(&PlayStub));
    const auto with = [](decltype(&CCampaignDialog_Construct) fn) {
        return [fn](CCampaignDialog* dialog, test::Rng& r, std::uint32_t mostDerived) {
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(kit::Current().base + kGraphics),
                      reinterpret_cast<menus::CDrawThread*>(kit::Current().base + kGraphics + 0x10), r.Range(0, 71),
                      mostDerived);
        };
    };
    kit::CompareDialogConstructors<CCampaignDialog>(
        ctx, "CCampaignDialog", cases, 50, vbtables::kCCampaignDialog, vbtables::kCCampaignDialog_group,
        with(Original_CCampaignDialog_Construct), with(ours), [](CCampaignDialog*) {});
}

// Wrong: the back button's result not 1.
CCampaignDialog* __fastcall WrongConstruct(CCampaignDialog* self, void* edx, gfx::CGraphicsData* graphicsData,
                                           menus::CDrawThread* drawThread, std::int32_t mission,
                                           std::uint32_t mostDerived) {
    CCampaignDialog* const result = CCampaignDialog_Construct(self, edx, graphicsData, drawThread, mission, mostDerived);
    self->back_button.command_id = 2;
    return result;
}

}  // namespace

S3RE_TEST(CampaignDialogConstruct_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CCampaignDialog_Construct, 1000);
    S3RE_EXPECT(kit::g_dialogsThrown > 100);
}

S3RE_TEST(CampaignDialogConstruct_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

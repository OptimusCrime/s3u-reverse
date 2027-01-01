#include "game/ui/briefing_audio.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <string>

namespace s3re::game {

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
constexpr PixelRect kScreen{0, 0, 800, 600};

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
    return !dialog->draw_thread->PromptForCD(g_config.get().CampaignMissionCD(dialog->mission), 1).empty();
}

// 0x4793cb / 0x479569: the CD, then the spoken briefing.
void PlayBriefing(CCampaignDialog* dialog) {
    if (!HaveCD(dialog)) {
        return;
    }
    GameConfig& config = g_config.get();
    const auto kind = static_cast<std::int32_t>(config.CampaignMissionCD(dialog->mission));
    const auto index = static_cast<std::uint32_t>(config.PathIndexForFileKind(kind));
    const std::string file = config.PathString(index) + (&g_missionBriefingAudio.get()[0])[dialog->mission];
    Menus_PlayBriefingAudio(&file);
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

// Builds the screen before a campaign mission: its briefing and a second text, a picture of the campaign, start and
// back buttons; asks for the mission's CD and plays the spoken briefing, and marks the missions of the group up to this
// one as available (probably).
CCampaignDialog::CCampaignDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread, std::int32_t number)
    : CDialog(kScreen, build::GuiImage(graphicsData, kBackgroundImage)),
      draw_thread(drawThread),
      graphics(graphicsData),
      mission(number),
      briefing_view(Place{Scaled(21, 15, 175, 72)}, 1),
      goals_view(Place{Scaled(83, 83, 175, 135)}, 0),
      frame(Place{Scaled(20, 87, 80, 127)}, kNoPicture, kNoPicture),
      start_button(Place{Scaled(170, 139, 195, 145)}, kStartText, 0, kButtonStyle),
      back_button(Place{Scaled(140, 139, 165, 145)}, kBackText, 0, kButtonStyle),
      start_functor(this, ui::On<&CCampaignDialog::OnStartMission>) {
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

S3RE_METHOD(0x00478b90, CCampaignDialog::CCampaignDialog);

}  // namespace s3re::game

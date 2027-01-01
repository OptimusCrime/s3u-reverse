#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/screen_dialogs_layout.h"
#include "registration.h"
#include "msvc6/format.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <initializer_list>

namespace s3re::game {

namespace {

using ui::CScreenElement;
using ui::CStaticText;

constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kNoFrame = 0xffffffffu;
constexpr std::uint32_t kCaptionText = 0x900e7;  // raw-ok: a text id
constexpr std::uint32_t kFont = 0x24;
constexpr std::uint32_t kCaptionFormat = 0x25;
constexpr std::uint32_t kCaptionFontType = 7;
constexpr std::uint32_t kTextFormat = 0x11;
constexpr std::uint32_t kLabelFormat = 0x15;
constexpr std::uint32_t kButtonStyle = 0x20004;
constexpr std::uint32_t kMissionCdGfx = 0x3c0000;  // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kAmazonGfx = 0x300002;     // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kCloseResult = 1;
constexpr PixelRect kScreen{0, 0, 800, 600};

// The places, in pixels, shared by a text and the invisible button over it.
constexpr PixelRect kMissionCdText0{575, 388, 677, 422};
constexpr PixelRect kMissionCdText1{49, 424, 151, 485};
constexpr PixelRect kMissionCdText2{521, 96, 621, 130};
constexpr PixelRect kAmazonText0{63, 401, 170, 441};
constexpr PixelRect kAmazonText1{613, 495, 721, 535};

void AddChildren(CNationSelectDialog* dialog, std::initializer_list<CScreenElement*> children) {
    for (CScreenElement* const child : children) {
        dialog->CScreenGroup::AddChild(child);
    }
}

void SetCaption(CStaticText& caption) {
    caption.SetFormat(kCaptionFormat);
    caption.SetFontType(kCaptionFontType);
}

void SetTextId(CStaticText& label, std::uint32_t textId) {
    label.SetTextId(textId);
    label.SetFormat(kLabelFormat);
}

void SetText(CStaticText& label, const char* text) {
    SetLabel(label, text);
    label.SetFormat(kTextFormat);
}

// 0x4780e1: mode 0.
void SetUpRaces(CNationSelectDialog* dialog, gfx::CGraphicsData* graphics) {
    dialog->background = gfx::GuiImage(graphics, 0x20007);
    dialog->race_picture0.command_id = 14;
    dialog->race_picture1.command_id = 15;
    dialog->race_button1.command_id = 15;
    dialog->race_picture2.command_id = 16;
    dialog->race_button0.command_id = 14;
    dialog->race_button2.command_id = 16;
    SetCaption(dialog->caption0);
    SetTextId(dialog->race_label0, 0x900ea);
    SetTextId(dialog->race_label1, 0x900eb);
    SetTextId(dialog->race_label2, 0x900ec);
    AddChildren(dialog, {dialog->close_button.Element(), &dialog->race_label0, &dialog->race_label2,
                         &dialog->race_label1, dialog->race_picture0.Element(), dialog->race_picture1.Element(),
                         dialog->race_picture2.Element(), dialog->race_button0.Element(),
                         dialog->race_button1.Element(), dialog->race_button2.Element(), &dialog->caption0});
}

// 0x4782c7: mode 1.
void SetUpMissionCd(CNationSelectDialog* dialog, gfx::CGraphicsData* graphics) {
    dialog->background = gfx::GuiImage(graphics, 0x3c0004);
    dialog->campaign_button1.command_id = 18;
    dialog->mission_cd_picture1.command_id = 18;
    dialog->campaign_button0.command_id = 17;
    dialog->campaign_button2.command_id = 19;
    dialog->mission_cd_picture0.command_id = 17;
    dialog->mission_cd_picture2.command_id = 19;
    SetCaption(dialog->caption1);
    SetText(dialog->mission_cd_text0, graphics->TextAddress(0x90126, g_config.get().Dword28()));
    SetText(dialog->mission_cd_text1, graphics->TextAddress(0x90127, g_config.get().Dword28()));
    SetText(dialog->mission_cd_text2, graphics->TextAddress(0x90128, g_config.get().Dword28()));
    AddChildren(dialog,
                {dialog->close_button.Element(), dialog->campaign_button0.Element(), dialog->campaign_button1.Element(),
                 dialog->campaign_button2.Element(), &dialog->mission_cd_text0, &dialog->mission_cd_text2,
                 &dialog->mission_cd_text1, dialog->mission_cd_picture0.Element(),
                 dialog->mission_cd_picture2.Element(), dialog->mission_cd_picture1.Element(), &dialog->caption1});
}

// 0x4787f7: mode 2.
void SetUpAmazons(CNationSelectDialog* dialog, gfx::CGraphicsData* graphics) {
    dialog->background = gfx::GuiImage(graphics, 0x300001);
    dialog->campaign_button3.command_id = 20;
    dialog->amazon_picture0.command_id = 20;
    dialog->campaign_button4.command_id = 21;
    dialog->amazon_picture1.command_id = 21;
    SetCaption(dialog->caption2);
    SetText(dialog->amazon_text0, graphics->TextAddress(0x90164, kAnyVariant));
    SetText(dialog->amazon_text1, graphics->TextAddress(0x90165, kAnyVariant));
    AddChildren(dialog, {dialog->close_button.Element(), dialog->campaign_button3.Element(),
                         dialog->campaign_button4.Element(), &dialog->amazon_text0, &dialog->amazon_text1,
                         dialog->amazon_picture0.Element(), dialog->amazon_picture1.Element(), &dialog->caption2});
}

}  // namespace

// Builds the race selection screen (and, by `mode`, two related pages of the same dialog): its buttons, picture buttons
// and texts, and picks the background and the children shown for the page.
CNationSelectDialog::CNationSelectDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* /*unused*/,
                                         std::uint32_t page)
    : CDialog(kScreen, gfx::GfxDword{}),
      mode(page),
      race_picture0(Scaled(81, 24, 118, 118), 0),
      race_picture1(Scaled(35, 24, 71, 91), 0),
      race_picture2(Scaled(124, 24, 161, 91), 0),
      race_button0(Place{Scaled(60, 110, 86, 121)}, 0x9002d, 0, kButtonStyle),
      race_button1(Place{Scaled(14, 41, 40, 52)}, 0x9002e, 0, kButtonStyle),
      race_button2(Place{Scaled(166, 50, 192, 61)}, 0x9002f, 0, kButtonStyle),
      campaign_button0(Place{{635, 174, 755, 365}}, 0, kMissionCdGfx, kNoFrame, 0, 0),
      campaign_button1(Place{{70, 281, 278, 448}}, 0, kMissionCdGfx, kNoFrame, 1, 1),
      campaign_button2(Place{{419, 35, 521, 235}}, 0, kMissionCdGfx, kNoFrame, 2, 2),
      campaign_button3(Place{{46, 104, 209, 387}}, 0, kAmazonGfx, kNoFrame, 1, 1),
      campaign_button4(Place{{381, 416, 589, 597}}, 0, kAmazonGfx, kNoFrame, 0, 0),
      race_label0(Place{Scaled(83, 126, 115, 136)}, &kNoCaption, kFont),
      race_label1(Place{Scaled(27, 89, 59, 99)}, &kNoCaption, kFont),
      race_label2(Place{Scaled(146, 89, 178, 99)}, &kNoCaption, kFont),
      mission_cd_text0(Place{kMissionCdText0}, &kNoCaption, kFont),
      mission_cd_text1(Place{kMissionCdText1}, &kNoCaption, kFont),
      mission_cd_text2(Place{kMissionCdText2}, &kNoCaption, kFont),
      mission_cd_picture0(kMissionCdText0, 0),
      mission_cd_picture1(kMissionCdText1, 0),
      mission_cd_picture2(kMissionCdText2, 0),
      amazon_text0(Place{kAmazonText0}, &kNoCaption, kFont),
      amazon_text1(Place{kAmazonText1}, &kNoCaption, kFont),
      amazon_picture0(kAmazonText0, 0),
      amazon_picture1(kAmazonText1, 0),
      caption0(Place{Scaled(72, 9, 130, 15)}, kCaptionText, kFont),
      caption1(Place{{285, 534, 512, 564}}, kCaptionText, kFont),
      caption2(Place{{284, 24, 515, 64}}, kCaptionText, kFont),
      close_button(Scaled(0, 0, 1, 1), 0) {
    close_button.command_id = kCloseResult;
    switch (mode) {
    case 0: SetUpRaces(this, graphicsData); break;
    case 1: SetUpMissionCd(this, graphicsData); break;
    case 2: SetUpAmazons(this, graphicsData); break;
    default: break;
    }
    SetCancelButton(&close_button);
}

S3RE_METHOD(0x00476f10, CNationSelectDialog::CNationSelectDialog);

}  // namespace s3re::game

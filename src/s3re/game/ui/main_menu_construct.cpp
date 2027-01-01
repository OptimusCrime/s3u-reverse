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
#include <array>

namespace s3re::game {

// The handler of the main menu's quit button: nothing (the button's result ends the menu): NoOp_ret4 (0x582530) under
// this type.
void CMainMenu_OnQuitButton(CMainMenu* /*self*/, ui::CScreenElement* /*sender*/) {}

namespace {

using ui::CTextButton;
namespace build = ui::build;

constexpr std::uint32_t kBackgroundImage = 0x20005;
constexpr std::uint32_t kPlainBackground = 0x20006;
constexpr std::uint32_t kAmazonBackground = 0x300002;    // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kAmazonBackground2 = 0x300003;   // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kAmazonGfx = 0x300000;           // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kGroup61Background = 0x3d0001;   // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kGroup61Background2 = 0x3d0002;  // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kGroup61Gfx = 0x3d0000;          // raw-ok: a graphics id (file << 16 | image)
constexpr std::uint32_t kButtonGfx = 0x20000;
constexpr std::uint32_t kButtonStyle = 10;
constexpr std::uint32_t kOptionTextOn = 0x90170;   // raw-ok: a text id
constexpr std::uint32_t kOptionTextOff = 0x90171;  // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kStaticTextFlags = 0x24;
constexpr std::uint32_t kLoadGameResult = 22;
constexpr std::uint32_t kQuitResult = 1;
constexpr std::int32_t kVersionDivisor = 100;
constexpr PixelRect kScreen{0, 0, 800, 600};

// A menu button's place: 20..63 wide, 8 high from `top` (in units of 4 pixels).
constexpr Place ButtonAt(std::int32_t top) { return Place{Scaled(20, top, 63, top + 8)}; }

bool Flag(std::uint32_t value) { return static_cast<std::uint8_t>(value) != 0; }

// Every menu button, in the order the original re-skins them.
std::array<CTextButton*, 13> Buttons(CMainMenu* menu) {
    return {
        &menu->tutorial_button,  &menu->campaign_button,      &menu->mission_cd_button, &menu->amazon_campaign_button,
        &menu->option_button,    &menu->single_player_button, &menu->lan_button,        &menu->internet_button,
        &menu->help_button,      &menu->tips_button,          &menu->credits_button,    &menu->quit_button,
        &menu->load_game_button,
    };
}

void SetGraphics(CMainMenu* menu, std::uint32_t file) {
    for (CTextButton* const button : Buttons(menu)) {
        button->SetGfxFile(file);
    }
}

}  // namespace

// Builds the game's main menu: the column of menu buttons (tutorial, campaigns, single player, LAN, options, help,
// credits, quit and others; the Amazon add-on or another graphics set re-skins them), the handlers behind them and the
// version text.
CMainMenu::CMainMenu(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread)
    : CDialog(kScreen, build::GuiImage(graphicsData, kBackgroundImage)),
      draw_thread(drawThread),
      graphics(graphicsData),
      tutorial_button(ButtonAt(5), 0x900e9, 0, kButtonGfx),
      campaign_button(ButtonAt(15), 0x9002c, 0, kButtonGfx),
      mission_cd_button(ButtonAt(25), 0x90122, 0, kButtonGfx),
      amazon_campaign_button(ButtonAt(35), 0x90166, 0, kButtonGfx),
      option_button(ButtonAt(45), TextCopy(texts::kBlah.c_str()).get(), 1, kButtonGfx),  // (its text is set below)
      single_player_button(ButtonAt(55), 0x90000, 0, kButtonGfx),
      lan_button(ButtonAt(65), 0x90001, 0, kButtonGfx),
      internet_button(ButtonAt(75), 0x90002, 0, kButtonGfx),
      help_button(ButtonAt(100), 0x900d3, 0, kButtonGfx),
      tips_button(ButtonAt(110), 0x90123, 0, kButtonGfx),
      credits_button(ButtonAt(120), 0x900d4, 0, kButtonGfx),
      quit_button(ButtonAt(135), 0x90003, 0, kButtonGfx),
      load_game_button(ButtonAt(85), 0x900d5, 0, kButtonGfx),
      version_text(Place{Scaled(8, 143, 195, 149)}, &kNoCaption, kStaticTextFlags),
      tutorial_functor(this, ui::On<&CMainMenu::OnTutorialButton>),
      campaign_functor(this, ui::On<&CMainMenu::OnCampaignButton>),
      option_functor(this, ui::On<&CMainMenu::OnOptionButton>),
      help_functor(this, ui::On<&CMainMenu::OnHelpButton>),
      credits_functor(this, ui::On<&CMainMenu::OnCredits>),
      single_player_functor(this, ui::On<&CMainMenu::OnSinglePlayerButton>),
      lan_functor(this, ui::On<&CMainMenu::OnLanButton>),
      internet_functor(this, ui::On<&CMainMenu::OnInternetButton>),
      quit_functor(this, ui::On<&CMainMenu_OnQuitButton>) {
    GameConfig& config = g_config.get();
    option_button.SetChecked(config.GetByte189());
    // 0x474818 / 0x474a2c: the option button's text.
    const std::uint32_t optionText = config.GetByte189() != 0 ? kOptionTextOn : kOptionTextOff;
    option_button.SetText(TextCopy(graphics->TextAddress(optionText, kAnyVariant)).get());

    // 0x474c4a: the background and the button graphics.
    if (config.Dword28() == 0) {
        background = gfx::GuiImage(graphics, kPlainBackground);
    }
    if (Flag(config.HasAmazons())) {
        background = gfx::GuiImage(graphics, config.Dword28() == 0 ? kAmazonBackground : kAmazonBackground2);
        SetGraphics(this, kAmazonGfx);
    }
    if (Flag(config.GfxGroup61())) {
        background = gfx::GuiImage(graphics, config.Dword28() == 0 ? kGroup61Background : kGroup61Background2);
        SetGraphics(this, kGroup61Gfx);
    }
    for (CTextButton* const button : Buttons(this)) {
        button->SetStyle(kButtonStyle);
    }

    // 0x474f7a: the buttons' functors and results.
    tutorial_button.click_functor = &tutorial_functor;
    credits_button.click_functor = &credits_functor;
    option_button.click_functor = &option_functor;
    single_player_button.click_functor = &single_player_functor;
    lan_button.click_functor = &lan_functor;
    internet_button.click_functor = &internet_functor;
    help_button.click_functor = &help_functor;
    tips_button.click_functor = &help_functor;
    // The three campaign buttons share OnCampaignButton.
    campaign_button.click_functor = &campaign_functor;
    mission_cd_button.click_functor = &campaign_functor;
    amazon_campaign_button.click_functor = &campaign_functor;
    load_game_button.command_id = kLoadGameResult;
    quit_button.click_functor = &quit_functor;
    quit_button.command_id = kQuitResult;

    if (Flag(config.HasAmazons()) && !Flag(config.HasMissionCD())) {
        mission_cd_button.SetImages(kAmazonGfx, 1, 1, kAnyVariant);
    }

    // 0x475034: the children.
    CScreenGroup::AddChild(tutorial_button.Element());
    CScreenGroup::AddChild(campaign_button.Element());
    const bool showMissionCd = Flag(config.HasMissionCD()) || Flag(config.HasAmazons());
    ShowChild(showMissionCd ? 1u : 0u, mission_cd_button.Element());
    if (Flag(config.HasAmazons())) {
        CScreenGroup::AddChild(amazon_campaign_button.Element());
    }
    if (Flag(config.Byte15A())) {
        CScreenGroup::AddChild(tips_button.Element());
    }
    CScreenGroup::AddChild(single_player_button.Element());
    CScreenGroup::AddChild(lan_button.Element());
    CScreenGroup::AddChild(internet_button.Element());
    CScreenGroup::AddChild(load_game_button.Element());
    CScreenGroup::AddChild(help_button.Element());
    CScreenGroup::AddChild(credits_button.Element());
    CScreenGroup::AddChild(quit_button.Element());
    CScreenGroup::AddChild(option_button.Element());
    CScreenGroup::AddChild(&version_text);
    SetCancelButton(&quit_button);

    // 0x47524b: the version text, "Version %i.%2i" (C division).
    char version[1024];
    const std::int32_t number = g_versionNumber;
    msvc6::Sprintf(version, texts::kVersionFormat.c_str(), number / kVersionDivisor, number % kVersionDivisor);
    SetLabel(version_text, version);
}

S3RE_METHOD(0x00474010, CMainMenu::CMainMenu);

}  // namespace s3re::game

#include "game/call.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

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

// Builds the "load game" screen: a list of savegames or campaigns with two tab buttons to switch between them and a
// load button.
CLoadGameDialog::CLoadGameDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread)
    : CDialog(Scaled(0, 0, 200, 150), build::GuiImage(graphicsData, kBackgroundImage)),
      draw_thread(drawThread),
      graphics(graphicsData),
      campaign_tab(0),
      list(Place{Scaled(50, 25, 150, 135)}, kListFlags, kDefaultLineHeight),
      load_button(Place{Scaled(170, 139, 195, 145)}, kLoadText, 0, kButtonStyle),
      title(Place{Scaled(78, 7, 130, 13)}, kTitleText, kTitleFont),
      saved_games_button(Place{Scaled(160, 25, 185, 31)}, kSavedGamesText, 1, kButtonStyle),
      campaigns_button(Place{Scaled(160, 35, 185, 41)}, kCampaignsText, 1, kButtonStyle),
      select_functor(this, ui::On<&CLoadGameDialog::OnEntryChosen>),
      tab_functor(this, ui::On<&CLoadGameDialog::OnTabButton>) {
    load_button.command_id = kLoadResult;
    list.AddColumnWithTextId(kNameColumnText, 0, 200, 0, nullptr);
    list.AddColumnWithTextId(kSecondColumnText, 0, 200, 0, nullptr);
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

S3RE_METHOD(0x0047a320, CLoadGameDialog::CLoadGameDialog);

}  // namespace s3re::game

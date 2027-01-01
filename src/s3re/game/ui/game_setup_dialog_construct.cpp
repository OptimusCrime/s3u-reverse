#include "containers/vector.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/framework/critical_section.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_group_access.h"
#include "game/net/menu_shared_layout.h"
#include "game/texts.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <memory>
#include <cstdint>
#include <initializer_list>
#include <string>

namespace s3re::game {

namespace {

namespace build = ui::build;

constexpr std::uint32_t kBackgroundImage = 0x2000d;
constexpr std::uint32_t kChooseMapPicture = 0x20015;
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kFont = 0x24;
constexpr std::uint32_t kTitleFont = 7;
constexpr std::uint32_t kTitleFormat = 0x25;
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kNoFrame = 0xffffffffu;
constexpr std::uint32_t kNameMaxLength = 32;
constexpr std::uint32_t kDefaultTimeout = 2;
constexpr std::uint32_t kDefaultNgoMinutes = 60;
constexpr std::uint32_t kInitialTeamCount = 2;
constexpr std::uint32_t kUpDownMax = 20;
constexpr PixelRect kScreen{0, 0, 800, 600};

// The game name gets "' game" after an 's', else "'s game" (0x485162).
void AppendGameSuffix(std::string* name) {
    const bool endsInS = !name->empty() && name->back() == 's';
    *name += endsInS ? texts::kGameNameSuffixS.c_str() : texts::kGameNameSuffix.c_str();
}

// 0x4851f9: the map file; the ASSERT "lpMapFile".
void MakeMapFile(CGameSetupDialog* dialog) { dialog->map_file = std::make_unique<fileformats::CMapFile>(0); }

// One drop-down list's entries, by text id (0x485353 and on). `items` was
// emptied, unless it is new.
void AddItems(const CGameSetupDialog* dialog, containers::Vector<std::string>& items,
              std::initializer_list<std::uint32_t> textIds) {
    for (const std::uint32_t id : textIds) {
        items.Append(*TextCopy(dialog->graphics->TextAddress(id, kAnyVariant)).get());
    }
}

// 0x485353: the drop-down lists and the map button.
void SetUpDropdowns(CGameSetupDialog* dialog, containers::Vector<std::string>& items) {
    AddItems(dialog, items, {0x9007cu, 0x9007du, 0x9007eu});
    dialog->team_setup_dropdown.SetItems(items);
    dialog->team_setup_dropdown.listener = &dialog->team_setup_functor;
    dialog->team_variant_dropdown.listener = &dialog->team_setup_functor;
    dialog->team_setup_dropdown.SetTooltipTextId(0x90115);
    dialog->team_variant_dropdown.SetTooltipTextId(0x90116);
    dialog->choose_map_button.click_functor = &dialog->choose_map_functor;
    dialog->choose_map_button.SetTooltipTextId(0x90117);
    items.Clear();
    AddItems(dialog, items, {0x90043u, 0x90044u, 0x90045u, 0x90046u});
    dialog->goods_dropdown.SetItems(items);
    dialog->goods_dropdown.SetTooltipTextId(0x90118);
    items.Clear();
    AddItems(dialog, items, {0x90131u, 0x90132u, 0x90133u});
    dialog->timeout_dropdown.SetItems(items);
    dialog->timeout_dropdown.SetTooltipTextId(0x90130);
}

// 0x4861c1: the up-downs and the team list.
void SetUpTeamControls(CGameSetupDialog* dialog) {
    dialog->team_count_updown.SetValue(kInitialTeamCount);
    dialog->team_count_updown.listener = &dialog->team_count_functor;
    dialog->team_count_updown.Element()->SetFlag1F(1);
    dialog->team_count_updown.SetTooltipTextId(0x90119);
    dialog->humans_updown.listener = &dialog->per_team_functor;
    dialog->humans_updown.Element()->SetFlag1F(1);
    dialog->humans_updown.SetTooltipTextId(0x9011a);
    dialog->computers_updown.listener = &dialog->per_team_functor;
    dialog->computers_updown.Element()->SetFlag1F(1);
    dialog->computers_updown.SetTooltipTextId(0x9011b);
    ui::CListView& list = dialog->team_list;
    list.AddColumn(5, 32, 0, nullptr);
    list.AddColumnWithTextId(0x900cd, 6, 76, 38, nullptr);
    list.AddColumnWithTextId(0x900ce, 6, 76, 38, nullptr);
    list.cell_listener = &dialog->team_list_functor;
    list.Element()->SetFlag1F(1);
    list.SetColumnTooltip(1, 0x9011c);
    list.SetColumnTooltip(2, 0x9011d);
}

// 0x4862eb: the buttons' functors, the fonts, the tooltips.
void SetUpButtonsAndTexts(CGameSetupDialog* dialog) {
    dialog->ok_button.click_functor = &dialog->ok_functor;
    dialog->cancel_button.click_functor = &dialog->cancel_functor;
    dialog->name_edit.SetMaxLength(kNameMaxLength);
    dialog->title.SetFontType(kTitleFont);
    dialog->title.SetFormat(kTitleFormat);
    dialog->map_label.SetFontType(kTitleFont);
    dialog->teams_label.SetFontType(kTitleFont);
    dialog->players_label.SetFontType(kTitleFont);
    dialog->team_list_label.SetFontType(kTitleFont);
    dialog->fixed_setup_button.click_functor = &dialog->game_type_functor;
    dialog->duel_button.click_functor = &dialog->game_type_functor;
    dialog->clan_button.click_functor = &dialog->game_type_functor;
    dialog->fixed_setup_button.SetTooltipTextId(0x90141);
    dialog->duel_button.SetTooltipTextId(0x90142);
    dialog->clan_button.SetTooltipTextId(0x90143);
    dialog->amazons_button.SetTooltipTextId(0x90161);
    dialog->goods_objective_button.SetTooltipTextId(0x90163);
    dialog->goods_objective_button.click_functor = &dialog->game_type_functor;
}

// Adds children to the dialog's group.
void AddChildren(CGameSetupDialog* dialog, std::initializer_list<ui::CScreenElement*> children) {
    for (ui::CScreenElement* const child : children) {
        dialog->CScreenGroup::AddChild(child);
    }
}

// 0x4865a1: the multiplayer options, under the shared data's lock.
void AddMultiplayerControls(CGameSetupDialog* dialog) {
    const GameLock lock(dialog->shared->GetLock());
    if (dialog->shared->online != 0) {
        AddChildren(dialog, {dialog->fixed_setup_button.Element(), dialog->duel_button.Element()});
        if (dialog->shared->lobby_client->GetOwnPlayer().clan != 0) {
            dialog->CScreenGroup::AddChild(dialog->clan_button.Element());
        }
    }
    AddChildren(dialog, {&dialog->timeout_label, dialog->timeout_dropdown.Element()});
    if (static_cast<std::uint8_t>(g_config.get().HasAmazons()) != 0) {
        dialog->CScreenGroup::AddChild(dialog->amazons_button.Element());
    }
    AddChildren(dialog, {dialog->goods_objective_button.Element(), dialog->fixed_setup_button.Element()});
}

}  // namespace

// Builds the multiplayer "game setup" dialog the host fills in: game name, map choice, goods, timeout, team setup, team
// counts, the game type and Amazons buttons and the team list, then applies the default team setup and updates the
// controls.
CGameSetupDialog::CGameSetupDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                   MenuSharedData* sharedData, std::uint32_t singlePlayer)
    : CDialog(kScreen, build::GuiImage(graphicsData, kBackgroundImage)),
      draw_thread(drawThread),
      shared(sharedData),
      graphics(graphicsData),
      title(Place{Scaled(78, 8, 129, 14)}, 0x900ed, kFont),
      name_label(Place{Scaled(63, 20, 93, 26)}, 0x90034, kFont),
      name_edit(Scaled(95, 20, 152, 26), &kNoCaption),
      map_label(Place{Scaled(5, 34, 95, 40)}, 0x900e0, kFont),
      choose_map_button(Place{Scaled(80, 42, 95, 49)}, 0, kChooseMapPicture, 0, 1, kNoFrame),
      folder_label(Place{Scaled(5, 42, 35, 48)}, 0x90036, kFont),
      map_folder_text(Place{Scaled(37, 42, 80, 48)}, &g_randomMapFolder, kFont),
      map_name_label(Place{Scaled(5, 50, 35, 56)}, 0x90037, kFont),
      map_name_text(Place{Scaled(37, 50, 95, 56)}, TextCopy(texts::kKarte.c_str()).get(), kFont),
      goods_label(Place{Scaled(5, 58, 35, 64)}, 0x90039, kFont),
      goods_dropdown(Place{Scaled(37, 58, 95, 64)}),
      timeout_label(Place{Scaled(143, 84, 173, 92)}, 0x9012f, kFont),
      timeout_dropdown(Place{Scaled(175, 84, 195, 92)}),
      fixed_setup_button(Place{Scaled(170, 112, 195, 118)}, 0x9013e, 1, kButtonStyle),
      duel_button(Place{Scaled(170, 124, 195, 130)}, 0x9013f, 1, kButtonStyle),
      clan_button(Place{Scaled(170, 130, 195, 135)}, 0x90140, 1, kButtonStyle),
      amazons_button(Place{Scaled(170, 104, 195, 110)}, 0x90160, 1, kButtonStyle),
      goods_objective_button(Place{Scaled(170, 118, 195, 124)}, 0x90162, 1, kButtonStyle),
      teams_label(Place{Scaled(5, 74, 95, 80)}, 0x900e1, kFont),
      setup_label(Place{Scaled(5, 82, 35, 88)}, 0x9003a, kFont),
      team_setup_dropdown(Place{Scaled(37, 82, 95, 88)}),
      team_variant_dropdown(Place{Scaled(37, 90, 95, 96)}),
      players_label(Place{Scaled(5, 105, 95, 111)}, 0x900e2, kFont),
      team_count_label(Place{Scaled(5, 113, 64, 119)}, 0x9003b, kFont),
      team_count_updown(Place{Scaled(66, 113, 78, 119)}, 1, kUpDownMax),
      per_team_label(Place{Scaled(5, 121, 64, 127)}, 0x9003c, kFont),
      humans_updown(Place{Scaled(66, 121, 78, 127)}, 1, kUpDownMax),
      computers_label(Place{Scaled(5, 129, 64, 135)}, 0x9003d, kFont),
      computers_updown(Place{Scaled(66, 129, 78, 135)}, 0, kUpDownMax),
      team_list_label(Place{Scaled(143, 34, 195, 40)}, 0x900e3, kFont),
      team_list(Place{Scaled(143, 42, 195, 83)}, 5, 24),
      cancel_button(Place{Scaled(140, 139, 165, 145)}, 0x9003f, 0, kButtonStyle),
      ok_button(Place{Scaled(170, 139, 195, 145)}, 0x9003e, 0, kButtonStyle),
      team_setup_functor(this, ui::On<&CGameSetupDialog::OnTeamSetupSelected>),
      choose_map_functor(this, ui::On<&CGameSetupDialog::OnChooseMap>),
      team_count_functor(this, ui::On<&CGameSetupDialog::OnTeamCountChanged>),
      team_list_functor(this, ui::On<&CGameSetupDialog::OnTeamListChanged>),
      ok_functor(this, ui::On<&CGameSetupDialog::OnOk>),
      cancel_functor(this, ui::On<&CGameSetupDialog::OnCancel>),
      per_team_functor(this, ui::On<&CGameSetupDialog::OnPlayersPerTeamChanged>),
      game_type_functor(this, ui::On<&CGameSetupDialog::OnGameTypeButton>),
      teams_locked(0),
      humans_locked(0),
      computers_locked(static_cast<std::uint8_t>(singlePlayer)),
      single_player(static_cast<std::uint8_t>(singlePlayer)),
      team_setup(1),
      team_variant(0),
      ladder(0),
      by_clan(0),
      team_count(0),
      shown_team_count(0),
      humans_default(1),
      computers_default(0),
      goods_choice(0),
      timeout_choice(kDefaultTimeout),
      random_amazons(static_cast<std::uint8_t>(g_config.get().HasAmazons())),
      map_needs_s3(0),
      goods_objective(0),
      ngo_minutes(kDefaultNgoMinutes),
      map_folder(),
      map_name(),
      game_name(*g_config.get().String14()),
      updating(0) {
    containers::Vector<std::string> items;

    // 0x485137: the variant, the game name's suffix, the map file.
    if (static_cast<std::uint8_t>(singlePlayer) != 0 || shared->online == 0) {
        team_variant = 1;
    }
    AppendGameSuffix(&game_name);
    MakeMapFile(this);
    name_edit.Element()->SetFlag1F(1);
    SetUpDropdowns(this, items);
    SetUpTeamControls(this);
    SetUpButtonsAndTexts(this);

    // 0x4863ca: the group's children.
    AddChildren(this, {&title, &map_label, choose_map_button.Element(), &folder_label, &map_folder_text,
                       &map_name_label, &map_name_text, &goods_label, &players_label, &team_count_label,
                       team_count_updown.Element(), &per_team_label, humans_updown.Element()});
    ShowChild(single_player == 0 ? 1u : 0u, &computers_label);
    ShowChild(single_player == 0 ? 1u : 0u, computers_updown.Element());
    AddChildren(this, {&team_list_label, team_list.Element(), cancel_button.Element(), ok_button.Element()});
    if (single_player == 0) {
        AddMultiplayerControls(this);
    }
    AddChildren(this, {goods_dropdown.Element(), &teams_label, &setup_label, team_variant_dropdown.Element(),
                       team_setup_dropdown.Element(), &name_label, name_edit.Element()});
    ApplyTeamSetup();
    UpdateControls();
}

S3RE_METHOD(0x00484410, CGameSetupDialog::CGameSetupDialog);

}  // namespace s3re::game

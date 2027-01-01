#include "game/call.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>

namespace s3re::game {

namespace {

namespace build = ui::build;

constexpr std::uint32_t kBackgroundImage = 0x2000e;
constexpr std::uint32_t kImagePictures[] = {0x2001c, 0x2001d, 0x2001e, 0x2001f, 0x300001};  // raw-ok: picture ids
constexpr std::uint32_t kImageTooltips[] = {0x900fd, 0x900fe, 0x900ff, 0x90100, 0x90154};   // raw-ok: text ids
constexpr std::uint32_t kButtonStyle = 0x20001;
constexpr std::uint32_t kFont = 0x24;
constexpr std::uint32_t kListFlags = 5;
constexpr std::uint32_t kNoFrame = 0xffffffffu;
constexpr std::int32_t kMinLineHeight = 16;
constexpr PixelRect kScreen{0, 0, 800, 600};

// 0x48b98d: the player list's line height, at least 16 (the original calls
// GetLineHeight again when it is).
std::uint32_t LineHeight(ui::CScreenElement* element) {
    if (element->GetLineHeight(1) < kMinLineHeight) {
        return kMinLineHeight;
    }
    return static_cast<std::uint32_t>(element->GetLineHeight(1));
}

// The place of a race's button.
constexpr PixelRect RacePlace(std::int32_t race) { return Scaled(5 + 15 * race, 5, 17 + 15 * race, 17); }

// 0x48c0d9: the player list's columns.
void AddColumns(CGameLaunchDialog* dialog) {
    ui::CListView& list = dialog->player_list;
    const bool inLobby = dialog->in_lobby != 0;
    list.AddColumnWithTextId(0x900f5, 0, 120, 32, nullptr);
    if (inLobby) {
        list.AddColumn(0, 60, 32, nullptr);
    } else {
        list.AddColumnWithTextId(0x90168, 0, 60, 32, nullptr);
    }
    list.AddColumnWithTextId(0x900f6, 0, 80, 32, nullptr);
    list.AddColumn(3, 24, 0, inLobby ? nullptr : &dialog->team_functor);
    list.SetColumnTooltip(3, 0x900f8);
    list.AddColumn(5, 24, 0, nullptr);
    list.SetColumnTooltip(4, 0x900f9);
    if (inLobby) {
        list.AddColumn(2, 380, 0, nullptr);
        return;
    }
    list.AddColumnWithTextId(0x900f7, 2, 380, 0, &dialog->chat_functor);
    list.AddColumn(3, 24, 0, &dialog->ready_functor);
    list.SetColumnTooltip(6, 0x900fa);
    GameSettings& settings = g_gameSettings.get();
    if (static_cast<std::uint8_t>(settings.IsHost()) == 0) {
        return;
    }
    list.AddColumn(3, 24, 0, &dialog->remove_functor);
    list.SetColumnTooltip(7, 0x900fb);
    if (static_cast<std::uint8_t>(settings.IsSavegame()) == 0) {
        list.AddColumn(3, 24, 0, &dialog->close_slot_functor);
        list.SetColumnTooltip(8, 0x900fc);
    }
}

// 0x48c27f: the buttons' functors and tooltips.
void SetUpButtons(CGameLaunchDialog* dialog) {
    ui::CImageButton* const races[] = {&dialog->race_button0, &dialog->race_button1, &dialog->race_button2,
                                       &dialog->race_button3, &dialog->race_button4};
    for (ui::CImageButton* const race : races) {
        race->click_functor = &dialog->race_functor;
    }
    for (std::size_t i = 0; i < std::size(races); ++i) {
        races[i]->SetTooltipTextId(kImageTooltips[i]);
    }
    dialog->cancel_button.click_functor = &dialog->cancel_functor;
    dialog->start_button.click_functor = &dialog->start_functor;
    dialog->warp_button.click_functor = &dialog->warp_functor;
    for (CButton* const button :
         std::initializer_list<CButton*>{races[0], races[1], races[2], races[3], races[4], &dialog->cancel_button,
                                         &dialog->start_button, &dialog->warp_button}) {
        button->press_functor = &dialog->hover_on_functor;
        button->state_functor = &dialog->hover_off_functor;
    }
    dialog->warp_button.SetTooltipTextId(0x90101);
}

}  // namespace

// Builds the multiplayer game launch screen: the player list with its columns (depending on lobby, host and savegame),
// the race buttons, cancel / warp / start buttons and captions, then fills the player list.
CGameLaunchDialog::CGameLaunchDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                     MenuSharedData* sharedData, std::uint32_t inLobby)
    : CDialog(kScreen, build::GuiImage(graphicsData, kBackgroundImage)),
      draw_thread(drawThread),
      shared(sharedData),
      graphics(graphicsData),
      in_lobby(static_cast<std::uint8_t>(inLobby)),
      hover(0),
      player_list(Place{Scaled(5, 22, 195, 129)}, kListFlags, LineHeight(Element())),
      race_button0(Place{RacePlace(0)}, 0, kImagePictures[0], 0, 1, kNoFrame),
      race_button1(Place{RacePlace(1)}, 0, kImagePictures[1], 0, 1, kNoFrame),
      race_button2(Place{RacePlace(2)}, 0, kImagePictures[2], 0, 1, kNoFrame),
      race_button3(Place{RacePlace(3)}, 0, kImagePictures[3], 0, 1, kNoFrame),
      race_button4(Place{RacePlace(4)}, 0, kImagePictures[4], 0, 1, kNoFrame),
      cancel_button(Place{Scaled(110, 139, 135, 145)}, 0x90050, 0, kButtonStyle),
      warp_button(Place{Scaled(140, 139, 165, 145)}, 0x90052, 0, kButtonStyle),
      start_button(Place{Scaled(170, 139, 195, 145)}, 0x90051, 0, kButtonStyle),
      status_text(Place{Scaled(5, 139, 90, 145)}, 0x90014, kFont),
      map_text(Place{Scaled(125, 5, 195, 11)}, &kNoCaption, kFont),
      goods_text(Place{Scaled(125, 11, 195, 17)}, &kNoCaption, kFont),
      objective_text(Place{Scaled(5, 129, 90, 135)}, 0x90169, kFont),
      cancel_functor(this, ui::On<&CGameLaunchDialog::OnCancel>),
      start_functor(this, ui::On<&CGameLaunchDialog::OnStartGame>),
      warp_functor(this, ui::On<&CGameLaunchDialog::OnWarp>),
      idle_functor(this, ui::On<&CGameLaunchDialog::OnIdle>),
      ready_functor(this, ui::On<&CGameLaunchDialog::OnReadyCell>),
      chat_functor(this, ui::On<&CGameLaunchDialog::OnChatCell>),
      remove_functor(this, ui::On<&CGameLaunchDialog::OnRemovePlayerCell>),
      close_slot_functor(this, ui::On<&CGameLaunchDialog::OnCloseSlotCell>),
      team_functor(this, ui::On<&CGameLaunchDialog::OnTeamCell>),
      race_functor(this, ui::On<&CGameLaunchDialog::OnRaceButton>),
      hover_on_functor(this, ui::On<&CGameLaunchDialog::OnHoverOn>),
      hover_off_functor(this, ui::On<&CGameLaunchDialog::OnHoverOff>) {
    player_list.Element()->SetFlag1F(1);
    AddColumns(this);
    SetUpButtons(this);
    // 0x48c383: the group's children.
    CScreenGroup::AddChild(player_list.Element());
    CScreenGroup::AddChild(cancel_button.Element());
    CScreenGroup::AddChild(&map_text);
    CScreenGroup::AddChild(&goods_text);
    CScreenGroup::AddChild(&status_text);
    CScreenGroup::AddChild(race_button0.Element());
    CScreenGroup::AddChild(race_button1.Element());
    CScreenGroup::AddChild(race_button2.Element());
    CScreenGroup::AddChild(race_button3.Element());
    ShowChild(g_gameSettings.get().RandomRaceAmazons() & 0xff, race_button4.Element());
    CScreenGroup::AddChild(&objective_text);
    if (static_cast<std::uint8_t>(g_gameSettings.get().IsHost()) != 0 && shared->online == 0) {
        CScreenGroup::AddChild(start_button.Element());
    }
    player_list.timer_functor = &idle_functor;
    UpdatePlayerList();
}

S3RE_METHOD(0x0048b8d0, CGameLaunchDialog::CGameLaunchDialog);

}  // namespace s3re::game

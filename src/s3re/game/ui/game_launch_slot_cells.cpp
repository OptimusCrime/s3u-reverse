// The host's cells in the game launch dialog's player list: "remove player" and "close slot". Both do nothing unless
// the game is being set up (net states 4 and 5) and, in the lobby, the game still has its group there.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/framework/critical_section.h"
#include "game/ui/inline_message_kit.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr std::int32_t kNetStateLaunch = 4;
constexpr std::int32_t kNetStateLaunchReady = 5;
constexpr std::uint32_t kTypeOpen = 0;
constexpr std::uint32_t kTypeHuman = 1;
constexpr std::uint32_t kTypeComputer = 2;
constexpr std::uint32_t kTypeClosed = 4;
constexpr std::uint32_t kTextSelfKick = 0x90029;     // raw-ok: text ids
constexpr std::uint32_t kTextLadder = 0x90138;       // raw-ok
constexpr std::uint32_t kTextEconomicWar = 0x9016c;  // raw-ok
constexpr std::uint32_t kTextConfirmKick = 0x90028;  // raw-ok
constexpr std::uint32_t kButtonsOk = 1;
constexpr std::uint32_t kButtonsYesNo = 3;
constexpr std::uint32_t kAnswerYes = 1;

// A game text in a message box; whether the player answered yes.
bool Show(CGameLaunchDialog* self, std::uint32_t textId, std::uint32_t buttons = kButtonsOk) {
    return ui::message::ShowTextMessage(self->graphics, self->draw_thread, textId, buttons) == kAnswerYes;
}

void SetPlayerType(CGameLaunchDialog* self, std::uint32_t row, std::uint32_t type) {
    g_gameSettings.get().SetPlayerType(self->PlayerIdForRow(row), type);
}

// Whether the host can change the slots now, and whether in the lobby.
bool CanChangeSlots(CGameLaunchDialog* self, bool& inLobby) {
    if (static_cast<std::uint8_t>(g_gameSettings->FirstSetupHasParty()) == 0) {
        return false;
    }
    lobby::Group group;
    std::int32_t netState = 0;
    {
        const GameLock locked(self->shared->GetLock());
        inLobby = self->shared->online != 0;
        netState = self->shared->net_state;
        if (inLobby) {
            group = self->shared->lobby_manager->GetStateGroup(0);
        }
    }
    if (netState != kNetStateLaunch && netState != kNetStateLaunchReady) {
        return false;
    }
    return !inLobby || group.IsValid();
}

// In the lobby: the lobby's description of the game updated.
void UpdateLobby(CGameLaunchDialog* self, bool inLobby) {
    const GameLock locked(self->shared->GetLock());
    if (inLobby) {
        GameSettings& settings = g_gameSettings.get();
        std::string name = settings.MapName();
        self->shared->lobby_manager->UpdateGameGroup(&name, settings.HumanPlayerCount(), settings.ComputerPlayerCount(),
                                                     settings.TeamCount(), settings.Option2A());
    }
}

}  // namespace

S3RE_METHOD(0x0048c8b0, CGameLaunchDialog::OnRemovePlayerCell);
S3RE_METHOD(0x0048cfd0, CGameLaunchDialog::OnCloseSlotCell);

// The host clicked the "remove player" cell of a player row: opens the slot of a computer player, or kicks a human
// player after a confirmation (not oneself; in a ladder game or an economic war an open slot cannot be given a computer
// player), then tells the lobby.
std::uint32_t CGameLaunchDialog::OnRemovePlayerCell(ui::CScreenElement*, std::uint32_t row, std::uint32_t) {
    bool inLobby = false;
    if (!CanChangeSlots(this, inLobby)) {
        return 0;
    }
    DirkPlayer setup(*g_gameSettings->PlayerSetup(PlayerIdForRow(row)));
    if (setup.PlayerId() == g_gameSettings->LocalPlayerId()) {
        Show(this, kTextSelfKick);
        return 0;
    }
    if (setup.Type() == kTypeOpen) {
        if (g_gameSettings->Option2A() != 0) {
            Show(this, kTextLadder);
        } else if (g_gameSettings->GoodsObjective() != 0) {
            Show(this, kTextEconomicWar);
        } else {
            SetPlayerType(this, row, kTypeComputer);
        }
    } else if (setup.Type() == kTypeComputer) {
        if (static_cast<std::uint8_t>(setup.Byte60()) == 0) {
            SetPlayerType(this, row, kTypeOpen);
        }
    } else if (setup.Type() == kTypeHuman) {
        if (Show(this, kTextConfirmKick, kButtonsYesNo)) {
            SetPlayerType(this, row, kTypeOpen);
        }
    }
    UpdateLobby(this, inLobby);
    return 0;
}

// The host clicked the "close slot" cell of a player row: closes the slot (a human player after a confirmation) or
// opens a closed one (not oneself, not in a ladder game), then tells the lobby.
std::uint32_t CGameLaunchDialog::OnCloseSlotCell(ui::CScreenElement*, std::uint32_t row, std::uint32_t) {
    bool inLobby = false;
    if (!CanChangeSlots(this, inLobby)) {
        return 0;
    }
    const DirkPlayer setup(*g_gameSettings->PlayerSetup(PlayerIdForRow(row)));
    if (setup.PlayerId() == g_gameSettings->LocalPlayerId()) {
        Show(this, kTextSelfKick);
        return 0;
    }
    if (g_gameSettings->Option2A() != 0) {
        Show(this, kTextLadder);
        return 0;
    }
    if (setup.Type() == kTypeClosed) {
        SetPlayerType(this, row, kTypeOpen);
    } else if (setup.Type() != kTypeHuman || Show(this, kTextConfirmKick, kButtonsYesNo)) {
        SetPlayerType(this, row, kTypeClosed);
    }
    UpdateLobby(this, inLobby);
    return 0;
}

}  // namespace s3re::game

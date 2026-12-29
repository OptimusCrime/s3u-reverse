// Two cell handlers of the game launch dialog's player list
// (Menus::priv::CGameLaunchDialog, Dirk\netdialogs.cpp; r20-part4): the
// CListViewFunctors of the "remove player" (+0xc68) and "close slot"
// (+0xc80) columns. thiscall (column, row, unused) ret 0xc; EAX unused
// (CListViewFunctor::Invoke 0x499120 drops it; ours 0).
//
// Both:
//   a local LobbyClient::CGroup (0x5da750 / ~ 0x5dac50; EH state 0);
//   unless GameSettings::FirstSetupHasParty 0x431900: nothing more;
//   under the shared data's lock (CMenuSharedData::GetLock 0x4672d0 on
//     +0xc4, CLock 0x60da00 / ~ 0x60da20; state 1): its lobby flag (+0x15c)
//     and net state (+8); in the lobby the group = the lobby manager's
//     (+0x164) GetStateGroup 0x452390 (a temporary CGroup, state 2;
//     assigned by 0x5db590);
//   only in net states 4 and 5, and in the lobby only when the group's
//     HasField4 0x5da3a0;
//   the row's player setup copied (DirkPlayer copy 0x49eaf0 of
//     GameSettings::PlayerSetup 0x4351e0 (PlayerIdForRow 0x4916d0 (row));
//     ~ 0x49ec80; state 3);
//   the local player (GameSettings::LocalPlayerId 0x434cb0 == the setup's
//     +0x10): message 0x90029 ("You can't kill yourself"; states 4..8);
//   otherwise the action below, then under the lock again (state 24 / 19)
//     in the lobby CLobbyManager::UpdateGameGroup 0x454db0 (the map name
//     GameSettings::MapName 0x436a60 into a string; HumanPlayerCount
//     0x435ac0, ComputerPlayerCount 0x435ca0, TeamCount 0x435660,
//     Option2A 0x435aa0, called in reverse order);
// OnRemovePlayerCell 0x48c8b0, by the setup's type (+0x5c):
//   0 (open): for a ladder game (Option2A) message 0x90138, for an
//     economic war (GoodsObjective 0x437460) message 0x9016c, else
//     GameSettings::SetPlayerType 0x4347f0 (player, 2);
//   2 (computer): unless its Byte60 0x49f4c0 SetPlayerType(player, 0);
//   1 (human): when the confirmation 0x90028 (buttons 3) returns 1,
//     SetPlayerType(player, 0);
// OnCloseSlotCell 0x48cfd0:
//   for a ladder game: message 0x90138 (then nothing more);
//   type 4 (closed): SetPlayerType(player, 0); 1: when confirmed
//     SetPlayerType(player, 4); others: SetPlayerType(player, 4).
// The messages: the text (TextAddress 0x5faaa0 on +0xc8, variant -1) as a
//   string built through two temporaries, ShowMessageBox 0x496d50 on the
//   draw thread (+0xc0), the string destroyed (erase called or inlined,
//   _Tidy(true) called or inlined, as the original).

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
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here.
// ui/lobby_manager_game_update.cpp
// ui/lobby_manager_members.cpp
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here.
// framework/folded_getters.cpp
// framework/framework_helpers.cpp
// framework/framework_small.cpp
// framework/win32_locks.cpp
// graphics/graphics_helpers.cpp
// net/lobby_group.cpp
// net/menu_shared_data.cpp
// net/net_player_setup.cpp
// ui/game_launch_player_row.cpp
// ui/game_settings_counts.cpp

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::int32_t kNetStateLaunch = 4;
constexpr std::int32_t kNetStateLaunchReady = 5;
constexpr std::uint32_t kTypeOpen = 0;
constexpr std::uint32_t kTypeHuman = 1;
constexpr std::uint32_t kTypeComputer = 2;
constexpr std::uint32_t kTypeClosed = 4;
constexpr std::uint32_t kTextSelfKick = 0x90029;   // raw-ok: text ids
constexpr std::uint32_t kTextLadder = 0x90138;     // raw-ok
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
        String name;
        settings.MapName(&name);
        self->shared->lobby_manager->UpdateGameGroup(&name, settings.HumanPlayerCount(), settings.ComputerPlayerCount(),
                                                     settings.TeamCount(), settings.Option2A());
    }
}

}  // namespace

S3RE_METHOD(0x0048c8b0, CGameLaunchDialog::OnRemovePlayerCell);
S3RE_METHOD(0x0048cfd0, CGameLaunchDialog::OnCloseSlotCell);

// Purpose: The host clicked the "remove player" cell of a player row:
// opens the slot of a computer player, or kicks a human player after a
// confirmation (not oneself; in a ladder game or an economic war an open
// slot cannot be given a computer player), then tells the lobby.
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

// Purpose: The host clicked the "close slot" cell of a player row: closes
// the slot (a human player after a confirmation) or opens a closed one
// (not oneself, not in a ladder game), then tells the lobby.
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

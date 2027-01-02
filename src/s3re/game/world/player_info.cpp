// The player info table (g_playerInfo), filled when a world has been built from a map. A player's name is the lobby's or the
// one from the texts; a computer player has the text's name; other kinds of players have none.

#include "game/strings.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr int kTypeLocalPlayer = 1;  // Dirk::CPlayer::type
constexpr int kTypeComputer = 2;
constexpr int kType3 = 3;                  // shown as "(name)"
constexpr int kTextLocalPlayer = 0x900c1;  // the single player's name (a text id, raw-ok)
constexpr int kTextComputer = 0x90053;     // a computer player's name (a text id, raw-ok)
constexpr int kCurrentLanguage = -1;
constexpr int kOutcomeUndecided = -1;

const DirkPlayer* SetupOf(int player) { return g_gameSettings.PlayerSetup(player); }

// The lobby's name of setup `player`.
std::string LobbyName(int player) { return SetupOf(player)->Name(); }

void SetName(std::string* name, int player) {
    const int type = SetupOf(player)->type;  // (the getter GetMemberDword5C)
    if (type == kTypeLocalPlayer) {
        if ((g_gameSettings.IsMultiplayer() & 0xff) != 0) {
            *name = LobbyName(player);
        } else {
            *name = OrEmpty(g_gfxData->TextAddress(kTextLocalPlayer));
        }
    } else if (type == kType3) {
        *name = texts::kOpenParenthesisOnly.c_str() + LobbyName(player) + texts::kCloseParenthesis.c_str();
    } else if (type == kTypeComputer) {
        *name = OrEmpty(g_gfxData->TextAddress(kTextComputer));
    }
}

}  // namespace

S3RE_METHOD(0x004fd0d0, CGameData::InitPlayerInfo);

// 0x4fd0d0: Fills the table of player names and values that the statistics and the end-of-game screen show (human,
// lobby or computer names), and counts the players taking part.
void CGameData::InitPlayerInfo() {
    g_activePlayerCount = 0;
    for (int p = 0; p < layout::kPlayers; ++p) {
        PlayerInfo& info = g_playerInfo[p];
        info.unk00 = 0;
        info.rank = 0;
        info.name.clear();
        SetName(&info.name, p);
        layout::Player& player = players[p];
        info.stats.team = player.team;
        info.stats.player = p;
        for (int* counter = &info.stats.score; counter <= &info.stats.kills; ++counter) {
            *counter = 0;
        }
        if (player.active != 0) {
            LogPlayerLandResources(p);
            player.chat_recipient = 1;
            g_activePlayerCount = g_activePlayerCount + 1;
        } else {
            player.chat_recipient = 0;
        }
    }
    g_gameOutcome = kOutcomeUndecided;
}

}  // namespace s3re::game

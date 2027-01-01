// The player info table (g_playerInfo), filled when a world has been built from a map. A player's name is the lobby's or the
// one from the texts; a computer player has the text's name; other kinds of players have none.

#include "game/strings.h"
#include "game/call.h"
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

constexpr std::uint32_t kTypeLocalPlayer = 1;  // Dirk::CPlayer::type
constexpr std::uint32_t kTypeComputer = 2;
constexpr std::uint32_t kType3 = 3;                  // shown as "(name)"
constexpr std::uint32_t kTextLocalPlayer = 0x900c1;  // the single player's name (a text id, raw-ok)
constexpr std::uint32_t kTextComputer = 0x90053;     // a computer player's name (a text id, raw-ok)
constexpr std::uint32_t kCurrentLanguage = 0xffffffff;
constexpr std::int32_t kOutcomeUndecided = -1;

const DirkPlayer* SetupOf(std::uint32_t player) { return g_gameSettings->PlayerSetup(player); }

const char* Text(std::uint32_t id) { return g_gfxData.get()->TextAddress(id, kCurrentLanguage); }

// The lobby's name of setup `player`.
std::string LobbyName(std::uint32_t player) { return SetupOf(player)->Name(); }

void SetName(std::string* name, std::uint32_t player) {
    const std::uint32_t type = SetupOf(player)->type;  // (the getter GetMemberDword5C)
    if (type == kTypeLocalPlayer) {
        if ((g_gameSettings->IsMultiplayer() & 0xff) != 0) {
            *name = LobbyName(player);
        } else {
            *name = OrEmpty(Text(kTextLocalPlayer));
        }
    } else if (type == kType3) {
        *name = texts::kOpenParenthesisOnly.c_str() + LobbyName(player) + texts::kCloseParenthesis.c_str();
    } else if (type == kTypeComputer) {
        *name = OrEmpty(Text(kTextComputer));
    }
}

}  // namespace

S3RE_METHOD(0x004fd0d0, CGameData::InitPlayerInfo);

// 0x4fd0d0: Fills the table of player names and values that the statistics and the end-of-game screen show (human,
// lobby or computer names), and counts the players taking part.
void CGameData::InitPlayerInfo() {
    g_activePlayerCount = 0;
    for (std::uint32_t p = 0; p < layout::kPlayers; ++p) {
        PlayerInfo& info = g_playerInfo[p];
        info.unk00 = 0;
        info.rank = 0;
        info.name.clear();
        SetName(&info.name, p);
        layout::Player& player = players[p];
        info.stats.team = player.team;
        info.stats.player = static_cast<std::int32_t>(p);
        for (std::int32_t* counter = &info.stats.score; counter <= &info.stats.kills; ++counter) {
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

// The lobby during a game: its chat and status messages, and the game's result for the lobby server.

#include "game/logic/message_lines.h"
#include "game/framework/virtuals.h"
#include "game/call.h"
#include "game/strings.h"
#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/layout.h"
#include "game/texts.h"
#include "game/logic/logic_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/format.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::replay {}  // namespace s3re::replay

namespace s3re::game {
struct DirkPlayer;
}  // namespace s3re::game

namespace s3re::msvc6 {}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

constexpr std::uint32_t kTextLadderConnectionsLost = 0x90147;  // raw-ok: text id, not an offset
constexpr std::uint32_t kCurrentLanguage = 0xffffffff;
constexpr std::uint32_t kPlayers = 20;
constexpr std::uint8_t kConnectedToLobby = 1;
constexpr std::uint32_t kMessageBytes = 0x400;

const char* GfxText(std::uint32_t id) { return g_gfxData.get()->TextAddress(id, kCurrentLanguage); }

bool IsLadderGame() { return static_cast<std::uint8_t>(g_gameSettings->Option2A()) != 0; }

// Shows the text `id` in a line of its own, in the player's colour.
void ShowMessageText(CLogicThread* thread, std::uint32_t id) {
    char buffer[kMessageBytes];
    msvc6::Sprintf(buffer, GfxText(id));
    const std::string text(buffer);
    const std::u16string wide = NarrowToWideString(text);
    CLogicThread_ShowMessage(thread, wide, g_playerColourIndex[thread->world->local_player]);
}

// Shows `s` in `colour`.

// --- PollLobbyChat ---------------------------------------------------------

constexpr std::uint32_t kServerSender = 0;

void ShowServerMessage(CLogicThread* self, const lobby::ChatMessage& message) {
    const std::u16string wide = NarrowToWideString(message.text);
    const std::u16string line = texts::kWideServerPrefix.c_str() + wide;
    CLogicThread_ShowMessage(self, line, g_playerColourIndex[self->world->local_player]);
}

// --- SendGameStatusToLobby -------------------------------------------------

constexpr std::uint32_t kSetupNone = 0xff;  // of an unused setup, probably
constexpr std::uint32_t kStatusFlagNoSetup = 4;
constexpr std::uint32_t kStatusFlagKind2 = 1;
constexpr std::uint32_t kStatusFlagKind3 = 2;
constexpr std::uint32_t kGameFlagLadder = 1;
constexpr std::uint32_t kGameFlagNotValid = 2;
constexpr std::int32_t kNoWinner = -1;
constexpr std::uint8_t kNoBuildingOwner = 0xff;  // Building::owner of a free record

bool IsMilitary(const layout::Building& building) {
    const BuildingType type = building.art;
    return type == BuildingType::SmallTower || type == BuildingType::LargeTower || type == BuildingType::Castle;
}

// A player's record of the game setup (looked up again for every question,
// as the original does).
const DirkPlayer* SetupOf(std::uint32_t player) {
    return g_gameSettings->PlayerSetup(static_cast<std::int32_t>(player));
}

// Adds every playing player's record; true when a ladder game has a player
// without a lobby id.
bool CollectPlayers(CLogicThread* self, lobby::GameStatuses& players) {
    bool invalid = false;
    for (std::uint32_t p = 0; p < kPlayers; ++p) {
        if (self->world->players[p].active == 0) {
            continue;
        }
        lobby::GamePlayerStatus record{};
        record.player = p;
        record.lobbyId = self->world->per_player_1195d7c[p];
        if (IsLadderGame() && record.lobbyId == 0) {
            invalid = true;
        }
        record.team = self->world->players[p].team;
        record.race = Value(self->world->players[p].race);
        if (SetupOf(p)->Race() == kSetupNone) {
            record.flags |= kStatusFlagNoSetup;
        }
        if (SetupOf(p)->Type() == 2) {
            record.flags |= kStatusFlagKind2;
        }
        if (SetupOf(p)->Type() == 3) {
            record.flags |= kStatusFlagKind3;
        }
        players.Insert(record);
    }
    return invalid;
}

// The only team that has finished military buildings (-1: none or several).
std::int32_t FindWinner(CGameData* world) {
    std::uint16_t towers[kPlayers] = {};
    const std::uint32_t count = world->building_high_water;
    for (std::uint32_t n = 0; n < count; ++n) {
        const layout::Building& building = world->buildings[n + 1];  // records 1..high water
        if (building.owner == kNoBuildingOwner || building.buildup != 0 || !IsMilitary(building)) {
            continue;
        }
        const layout::Player& owner = world->players[building.owner];
        if (owner.active != 0) {
            ++towers[owner.team];
        }
    }
    std::uint16_t teams = 0;
    std::int32_t winner = kNoWinner;
    for (std::uint32_t t = 0; t < kPlayers; ++t) {
        if (towers[t] != 0) {
            ++teams;
            winner = static_cast<std::int32_t>(t);
        }
    }
    return teams > 1 ? kNoWinner : winner;
}

void ShowInvalidLadderGame(CLogicThread* self) {
    const std::uint32_t colour = g_playerColourIndex[self->world->local_player];
    std::u16string text(texts::kWideInvalidLadderId.c_str());
    CLogicThread_ShowMessage(self, text, colour);
}

void SendResult(CLogicThread* self, lobby::GameStatuses& players, std::uint32_t flags, std::int32_t winner) {
    DebugLog(texts::kLogicSendGameStatus, winner);
    self->lobby_client->SendGameStatus(&g_gameSettings->MapName(), players, flags, static_cast<std::uint32_t>(winner),
                                       static_cast<std::uint32_t>(g_gameTick));
}

void SendStatus(CLogicThread* self, bool force) {
    if (self->lobby == nullptr || static_cast<std::uint8_t>(self->lobby->IsLoggedIn()) == 0) {
        return;
    }
    lobby::GameStatuses players;
    const bool invalid = CollectPlayers(self, players);
    const std::int32_t winner = FindWinner(self->world.get());
    std::uint32_t flags = 0;
    if (IsLadderGame()) {
        flags = kGameFlagLadder;
    }
    if (self->desync_detected != 0) {
        flags |= kGameFlagNotValid;
    }
    if (invalid) {
        flags |= kGameFlagNotValid;
        DebugLog(texts::kLobbyInvalidLadderId, force ? 1u : 0u);
        ShowInvalidLadderGame(self);
    }
    if (force || (winner != kNoWinner && self->game_status_sent == 0)) {
        SendResult(self, players, flags, winner);
        if (!force) {
            self->game_status_sent = 1;
        }
    }
}

// --- PollLobbyStatus -------------------------------------------------------

constexpr std::uint32_t kStatusConnectionLost = 6;
constexpr std::uint32_t kStatusGameStored = 7;
constexpr std::uint32_t kTextLobbyConnectionLost = 0x90146;  // raw-ok: text id, not an offset
constexpr std::uint32_t kTextGameStatusStored = 0x90148;     // raw-ok: text id, not an offset
constexpr std::uint32_t kTextGameStatusInvalid = 0x90149;    // raw-ok: text id, not an offset
constexpr std::uint8_t kCommandMessage = 0x21;
constexpr std::uint8_t kClearPlayerFlag = 0xf2;
constexpr std::uint32_t kCommandBytes = 12;

void PushClearPlayerFlag(CLogicThread* self) {
    std::uint8_t message[kCommandBytes] = {};  // bytes 3 and 5..11: frame leftovers in the original
    message[0] = kCommandMessage;
    message[1] = kClearPlayerFlag;
    message[2] = static_cast<std::uint8_t>(kCommandBytes);
    message[4] = static_cast<std::uint8_t>(self->world->local_player);  // the payload's first byte
    replay::Hooked_MessageQueue_Push(self->toNet, message, static_cast<std::int32_t>(kCommandBytes / 4), 1);
}

void PollStatus(CLogicThread* self) {
    lobby::StatusMessage status{};
    if (self->lobby == nullptr || static_cast<std::uint8_t>(self->lobby->IsLoggedIn()) == 0) {
        return;
    }
    while (static_cast<std::uint8_t>(self->lobby_client->TakeStatusMessage(&status)) != 0) {
        const std::uint32_t value = status.GetValue();
        const std::uint32_t kind = status.GetKind();
        DebugLog(texts::kLobbyStatus, kind, value);
        switch (status.GetKind()) {
        case kStatusConnectionLost:
            if (status.GetValue() == 0) {
                break;
            }
            if (IsLadderGame()) {
                ShowMessageText(self, kTextLobbyConnectionLost);
            }
            PushClearPlayerFlag(self);
            break;
        case kStatusGameStored:
            if (!IsLadderGame()) {
                break;
            }
            if (status.GetValue() == 0) {
                ShowMessageText(self, kTextGameStatusStored);
            } else {
                ShowMessageText(self, kTextGameStatusInvalid);
            }
            break;
        default: break;
        }
    }
}

}  // namespace

S3RE_METHOD(0x005411b0, CLogicThread::CheckLobbyConnections);

// After a player left a ladder game: when no player is connected to the lobby any more, tells the player that the game
// no longer counts for the ladder.
void CLogicThread::CheckLobbyConnections() {
    for (std::uint32_t player = 0; player < kPlayers; ++player) {
        if (player_flags[player] == kConnectedToLobby) {
            return;
        }
    }
    if (!IsLadderGame()) {
        return;
    }
    ShowMessageText(this, kTextLadderConnectionsLost);
}

S3RE_METHOD(0x00540f40, CLogicThread::PollLobbyChat);

// Every step of a lobby game: shows the lobby server's new chat messages (sender 0, "[Server]: ...") in the message
// list; other players' chat messages are dropped here.
void CLogicThread::PollLobbyChat() {
    for (const lobby::ChatMessage& message : lobby_client->TakeChatMessages()) {
        if (message.GetMember8() == kServerSender) {
            ShowServerMessage(this, message);
        }
    }
}

S3RE_METHOD(0x00540980, CLogicThread::PollLobbyStatus);

// Every step of a lobby game: handles the lobby server's status answers: in a ladder game it says whether the game
// result was stored; when the lobby connection is lost it says so and tells the other players (through the command
// ClearPlayerFlag) that this player left the lobby.
void CLogicThread::PollLobbyStatus() { PollStatus(this); }

S3RE_METHOD(0x00540500, CLogicThread::SendGameStatusToLobby);

// Reports a lobby game's state to the lobby server: the players (lobby ids, teams, races), the winning team (the only
// one with military buildings) and whether the game counts for the ladder (not when a player has no lobby id, or after
// a desync); at the start of the game (`force`) and when a player has won or lost (only once, and only with a winner).
void CLogicThread::SendGameStatusToLobby(std::uint32_t force) {
    SendStatus(this, static_cast<std::uint8_t>(force) != 0);
}

}  // namespace s3re::game

// Player counts and the teams of the game settings (g_gameSettings).

#include "game/call.h"
#include "game/framework/critical_section.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::int32_t kNoMaximum = -1;
constexpr std::uint32_t kTypeHuman = 0;
constexpr std::uint32_t kTypeLocal = 1;
constexpr std::uint32_t kTypeComputer = 2;

// TeamLayoutKind's results.
namespace team_layout {
constexpr std::uint32_t kPairsWithOption = 0x1;
constexpr std::uint32_t kSinglesOrNone = 0x2;
constexpr std::uint32_t kPairs = 0x4;
constexpr std::uint32_t kTwoTwo = 0x8;
constexpr std::uint32_t kThreeFour = 0x10;
constexpr std::uint32_t kFiveUp = 0x20;
constexpr std::uint32_t kAllOneUp = 0x40;
constexpr std::uint32_t kSplit = 0x80;
constexpr std::uint32_t kOther = 0x100;
}  // namespace team_layout

}  // namespace

// Classifies how the players are split into teams (probably which team modes the game launch dialog and the lobby can
// offer).
std::uint32_t GameSettings::TeamLayoutKind() {
    // Whether every team has as many people as given, and no computer player.
    const auto everyTeam = [this](std::int32_t least, std::int32_t most) {
        return std::all_of(teams.begin(), teams.end(),
                           [&](CTeam& team) { return team.FitsPlayerCounts(least, most, 0, 0); });
    };
    if (teams.empty()) {
        return team_layout::kSinglesOrNone;
    }
    if (teams.size() == 2) {
        if (everyTeam(1, 1)) {
            return Option2A() != 0 ? team_layout::kPairsWithOption : team_layout::kPairs;
        }
        if (everyTeam(2, 2)) {
            return team_layout::kTwoTwo;
        }
        if (everyTeam(3, 4)) {
            return team_layout::kThreeFour;
        }
        if (everyTeam(5, kNoMaximum)) {
            return team_layout::kFiveUp;
        }
        // People against computer players.
        const bool split =
            teams[0].FitsPlayerCounts(1, kNoMaximum, 0, 0) && teams[1].FitsPlayerCounts(0, 0, 1, kNoMaximum);
        return split ? team_layout::kSplit : team_layout::kOther;
    }
    if (everyTeam(1, 1)) {
        return team_layout::kSinglesOrNone;
    }
    return everyTeam(1, kNoMaximum) ? team_layout::kAllOneUp : team_layout::kOther;
}

// Changes the type of one player slot (human, computer, open...) from the game launch dialog, telling the network code
// when the local player leaves its slot.
void GameSettings::SetPlayerType(std::int32_t index, std::uint32_t type) {
    constexpr std::uint32_t kLocal = 1;
    GameLock lock(&this->lock);
    const std::uint32_t current = player_setups.At(index).Type();
    if (current != type) {
        if (current == kLocal) {
            const std::uint32_t netId = player_setups.At(index).PlayerId();
            (value80)->KillPlayer(netId, 0);
        }
        player_setups.At(index).SetType(type);
    }
    if (TeamLayoutKind() != team_layout::kPairsWithOption) {
        option2a = 0;
        by_clan = 0;
    }
}

// How many human players (the local one included) the game being set up has.
std::uint32_t GameSettings::HumanPlayerCount() {
    const GameLock locked(&this->lock);
    return static_cast<std::uint32_t>(std::count_if(
        player_setups.begin(), player_setups.end(),
        [](const DirkPlayer& setup) { return setup.Type() == kTypeHuman || setup.Type() == kTypeLocal; }));
}

// How many computer players the game being set up has.
std::uint32_t GameSettings::ComputerPlayerCount() {
    const GameLock locked(&this->lock);
    return static_cast<std::uint32_t>(
        std::count_if(player_setups.begin(), player_setups.end(),
                      [](const DirkPlayer& setup) { return setup.Type() == kTypeComputer; }));
}

// Gives one team of the game being set up (the game launch dialog's player rows).
CTeam* GameSettings::TeamAt(std::int32_t index) {
    const GameLock locked(&this->lock);
    return &teams.At(index);
}

S3RE_METHOD(0x00435ac0, GameSettings::HumanPlayerCount);
S3RE_METHOD(0x00435ca0, GameSettings::ComputerPlayerCount);
S3RE_METHOD(0x00435680, GameSettings::TeamAt);
S3RE_METHOD(0x00436b90, GameSettings::TeamLayoutKind);
S3RE_METHOD(0x004347f0, GameSettings::SetPlayerType);

}  // namespace s3re::game

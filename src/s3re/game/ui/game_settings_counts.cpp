// Player counts and team access of the game settings (g_gameSettings,
// game_settings_layout.h; Dirk\GameParams.cpp). All thiscall, under the
// settings' lock (Win32::CLock), with the inlined vector operator[] of
// game_settings_vector_access.h.
//
// GameSettings::HumanPlayerCount (0x00435ac0): () -> how many player setups
//   (0..length-1, the length re-read per round) have type 0 or 1 (getter
//   0x49f350; human or local). Callers: CNetThread::vf09, the menus and
//   the network code. Was GameSetup_sub_435ac0.
// GameSettings::ComputerPlayerCount (0x00435ca0): () -> the same for type 2
//   (computer). Callers: the game launch dialog and Menu_sub_461410. Was
//   GameSetup_sub_435ca0.
// GameSettings::TeamAt (0x00435680): (index) ret 4 -> Dirk::CTeam*: the
//   team vector's (+0x3c) element through the inlined operator[] (CTeam's
//   copy constructor 0x4a03a0 and destructor 0x4a04d0 in its growth).
//   Caller: CGameLaunchDialog::PlayerIdForRow. Was GameSetup_sub_435680.
// GameSettings::TeamLayoutKind (0x00436b90): () -> a bit naming the shape
//   of the teams, without the lock. Each test is
//   Dirk::CTeam::FitsPlayerCounts 0x4a0950 on a team (minimum and maximum
//   humans and computers; game_team_slots.cpp). With exactly two teams, for
//   each team i (the index check 0x437e20 picks it): the tests (1, 1, 0, 0),
//   (2, 2, 0, 0), (3, 4, 0, 0), (5, -1, 0, 0), and (1, -1, 0, 0) on team 0
//   when i is 0 or (0, 0, 1, -1) on team 1 when i is 1 (inlined operator[],
//   growth through 0x4382a0). The first test passing for both gives 1 when
//   Option2A 0x435aa0 is set, else 4; then 8, 0x10, 0x20 for the next
//   three, 0x80 for the pair, else 0x100. Otherwise: no teams gives 2;
//   else each team (inlined operator[], growth through resize 0x437d00) is
//   tested with (1, 1, 0, 0) and (1, -1, 0, 0): all passing the first gives
//   2, all passing the second 0x40, else 0x100. Callers: SetPlayerType,
//   Menu_sub_461410, CMenuSharedData::UnlinkFromLobbyGame,
//   CGameLaunchDialog::OnWarp. Was GameSetup_sub_436b90.
// GameSettings::SetPlayerType (0x004347f0): (index, type) ret 8, under the
//   lock: when the setup's type differs (the setup through the inlined
//   operator[] with growth through resize 0x437820, before each use):
//   leaving type 1 (the local player) first calls Net_sub_4717e0 on the
//   object +0x80 with the setup's network id (getter 0x49f4d0; network
//   code, called as original code); then Dirk::CPlayer::SetType 0x49f360.
//   In both cases, unless TeamLayoutKind is 1, the bytes +0x2a and +0x2b are
//   cleared. Callers: the game launch dialog's remove-player and
//   close-slot cells. Was GameSetup_sub_4347f0.

#include "game/call.h"
#include "game/framework/critical_section.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "watcom/vector_base.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here.
// framework/folded_getters.cpp
// net/net_small.cpp
// ui/game_settings_access.cpp
// ui/game_settings_counts.cpp
// ui/game_settings_local_player.cpp
// ui/game_settings_vectors.cpp
// ui/game_teams.cpp
// ui/game_team_slots.cpp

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

// Purpose: Classifies how the players are split into teams (probably which
// team modes the game launch dialog and the lobby can offer).
std::uint32_t GameSettings::TeamLayoutKind() {
    // Whether every team has as many people as given, and no computer player.
    const auto everyTeam = [this](std::int32_t least, std::int32_t most) {
        return std::all_of(teams.begin(), teams.end(),
                           [&](CTeam& team) { return team.FitsPlayerCounts(least, most, 0, 0); });
    };
    if (teams.length == 0) {
        return team_layout::kSinglesOrNone;
    }
    if (teams.length == 2) {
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
        const bool split = teams[0].FitsPlayerCounts(1, kNoMaximum, 0, 0) && teams[1].FitsPlayerCounts(0, 0, 1, kNoMaximum);
        return split ? team_layout::kSplit : team_layout::kOther;
    }
    if (everyTeam(1, 1)) {
        return team_layout::kSinglesOrNone;
    }
    return everyTeam(1, kNoMaximum) ? team_layout::kAllOneUp : team_layout::kOther;
}

// Purpose: Changes the type of one player slot (human, computer, open...)
// from the game launch dialog, telling the network code when the local
// player leaves its slot.
void GameSettings::SetPlayerType(std::int32_t index, std::uint32_t type) {
    constexpr std::uint32_t kLocal = 1;
    GameLock lock(&this->lock);
    const std::uint32_t current = player_setups.Checked(index).Type();
    if (current != type) {
        if (current == kLocal) {
            const std::uint32_t netId =
                player_setups.Checked(index).PlayerId();
            (value80)->KillPlayer(netId, 0);
        }
        player_setups.Checked(index).SetType(type);
    }
    if (TeamLayoutKind() != team_layout::kPairsWithOption) {
        option2a = 0;
        by_clan = 0;
    }
}

// Purpose: How many human players (the local one included) the game being
// set up has.
std::uint32_t GameSettings::HumanPlayerCount() {
    const GameLock locked(&this->lock);
    return static_cast<std::uint32_t>(
        std::count_if(player_setups.begin(), player_setups.end(), [](const DirkPlayer& setup) {
            return setup.Type() == kTypeHuman || setup.Type() == kTypeLocal;
        }));
}

// Purpose: How many computer players the game being set up has.
std::uint32_t GameSettings::ComputerPlayerCount() {
    const GameLock locked(&this->lock);
    return static_cast<std::uint32_t>(
        std::count_if(player_setups.begin(), player_setups.end(),
                      [](const DirkPlayer& setup) { return setup.Type() == kTypeComputer; }));
}

// Purpose: Gives one team of the game being set up (the game launch
// dialog's player rows).
CTeam* GameSettings::TeamAt(std::int32_t index) {
    const GameLock locked(&this->lock);
    return &teams.Checked(index);
}

S3RE_METHOD(0x00435ac0, GameSettings::HumanPlayerCount);
S3RE_METHOD(0x00435ca0, GameSettings::ComputerPlayerCount);
S3RE_METHOD(0x00435680, GameSettings::TeamAt);
S3RE_METHOD(0x00436b90, GameSettings::TeamLayoutKind);
S3RE_METHOD(0x004347f0, GameSettings::SetPlayerType);

}  // namespace s3re::game

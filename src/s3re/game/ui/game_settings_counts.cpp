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
#include "game/ui/game_settings_vector_access.h"
#include "game/ui/game_settings_vectors.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/folded_getters.cpp
// net/net_small.cpp
// ui/game_settings_access.cpp
// ui/game_settings_counts.cpp
std::uint32_t __fastcall GameSettings_TeamLayoutKind(GameSettings* self, void*);
// ui/game_settings_local_player.cpp
// ui/game_settings_vectors.cpp
std::int32_t __fastcall TeamVector_Index(TeamVector* self, void*, std::int32_t index);
// ui/game_teams.cpp
CTeam* __fastcall CTeam_ConstructId(CTeam* self, void*, std::int32_t id);
void __fastcall CTeam_Destroy(CTeam* self, void*);
// ui/game_team_slots.cpp

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kSetupCopyConstruct = S3RE_CODE(0x0049eaf0, DirkPlayer_CopyConstruct);  // DirkPlayer(const&) (verified)
S3RE_CODE_CONSTANT std::uintptr_t kSetupDestruct = S3RE_CODE(0x0049ec80, DirkPlayer_Destruct);       // ~DirkPlayer (verified)
S3RE_CODE_CONSTANT std::uintptr_t kTeamCopyConstruct = S3RE_CODE(0x004a03a0, CTeam_CopyConstruct);   // Dirk::CTeam(const&) (verified)
S3RE_CODE_CONSTANT std::uintptr_t kTeamDestruct = S3RE_CODE(0x004a04d0, CTeam_Destroy);        // ~Dirk::CTeam (verified)
constexpr std::uint32_t kTypeHuman = 0;
constexpr std::uint32_t kTypeLocal = 1;
constexpr std::uint32_t kTypeComputer = 2;

const DirkPlayer* SetupAt(GameSettings* self, std::uint32_t index) {
    return InlinedVectorAt(self->player_setups.get(), static_cast<std::int32_t>(index),
                           S3RE_CALL(kSetupCopyConstruct, DirkPlayer_CopyConstruct),
                           S3RE_CALL(kSetupDestruct, DirkPlayer_Destruct));
}

std::uint32_t SetupType(const DirkPlayer* setup) {
    using GetterFn = std::uint32_t(__fastcall*)(const DirkPlayer* self, void* edx);
    return setup->Type();
}

constexpr std::uintptr_t kTeamIndexCheck = 0x00437e20;   // WCValSortedVector<CTeam>::IndexCheck (verified)
S3RE_CODE_CONSTANT std::uintptr_t kTeamResize = S3RE_CODE(0x00437d00, TeamVector_Resize);       // WCValSortedVector<CTeam>::resize (verified)
S3RE_CODE_CONSTANT std::uintptr_t kTeamResizeClamp = S3RE_CODE(0x004382a0, TeamVector_ResizeClampLength);  // GameSetup_sub_4382a0 (a team vector resize; original)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerResize = S3RE_CODE(0x00437820, PlayerVector_Resize);     // WCValOrderedVector<CPlayer>::resize (verified)

bool TeamTest(CTeam* team, std::int32_t a, std::int32_t b, std::int32_t c, std::int32_t d) {
    return (team->FitsPlayerCounts(a, b, c, d) & 0xff) != 0;
}

CTeam* CheckedTeam(TeamVector* teams, std::int32_t index) {
    const std::int32_t checked = S3RE_CALL(kTeamIndexCheck, TeamVector_Index)(teams, nullptr, index);
    return teams->Elements() + checked;
}

DirkPlayer* GrowingSetupAt(GameSettings* self, std::int32_t index) {
    return InlinedVectorAtResize<true>(self->player_setups.get(), index, S3RE_CALL(kPlayerResize, PlayerVector_Resize));
}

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
std::uint32_t __fastcall GameSettings_TeamLayoutKind(GameSettings* self, void*) {
    TeamVector* teams = self->teams.get();
    if (teams->length == 2) {
        bool pairs = true;
        bool twoTwo = true;
        bool threeFour = true;
        bool fiveUp = true;
        bool split = true;
        for (std::uint32_t i = 0; i < teams->length; ++i) {
            const auto index = static_cast<std::int32_t>(i);
            pairs = TeamTest(CheckedTeam(teams, index), 1, 1, 0, 0) && pairs;
            twoTwo = TeamTest(CheckedTeam(teams, index), 2, 2, 0, 0) && twoTwo;
            threeFour = TeamTest(CheckedTeam(teams, index), 3, 4, 0, 0) && threeFour;
            fiveUp = TeamTest(CheckedTeam(teams, index), 5, -1, 0, 0) && fiveUp;
            if (i == 0) {
                split = TeamTest(InlinedVectorAtResize<false>(teams, 0, S3RE_CALL(kTeamResizeClamp, TeamVector_ResizeClampLength)), 1, -1, 0, 0) && split;
            } else if (i == 1) {
                split = TeamTest(InlinedVectorAtResize<false>(teams, 1, S3RE_CALL(kTeamResizeClamp, TeamVector_ResizeClampLength)), 0, 0, 1, -1) && split;
            }
        }
        if (pairs) {
            using OptionFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx);
            const bool option = (self->Option2A() & 0xff) != 0;
            return option ? team_layout::kPairsWithOption : team_layout::kPairs;
        }
        if (twoTwo) {
            return team_layout::kTwoTwo;
        }
        if (threeFour) {
            return team_layout::kThreeFour;
        }
        if (fiveUp) {
            return team_layout::kFiveUp;
        }
        return split ? team_layout::kSplit : team_layout::kOther;
    }
    if (teams->length == 0) {
        return team_layout::kSinglesOrNone;
    }
    bool singles = true;
    bool allOneUp = true;
    for (std::uint32_t i = 0; i < teams->length; ++i) {
        const auto index = static_cast<std::int32_t>(i);
        singles = TeamTest(InlinedVectorAtResize<true>(teams, index, S3RE_CALL(kTeamResize, TeamVector_Resize)), 1, 1, 0, 0) && singles;
        allOneUp = TeamTest(InlinedVectorAtResize<true>(teams, index, S3RE_CALL(kTeamResize, TeamVector_Resize)), 1, -1, 0, 0) && allOneUp;
    }
    if (singles) {
        return team_layout::kSinglesOrNone;
    }
    return allOneUp ? team_layout::kAllOneUp : team_layout::kOther;
}

// Purpose: Changes the type of one player slot (human, computer, open...)
// from the game launch dialog, telling the network code when the local
// player leaves its slot.
void __fastcall GameSettings_SetPlayerType(GameSettings* self, void*, std::int32_t index, std::uint32_t type) {
    using SetupGetterFn = std::uint32_t(__fastcall*)(const DirkPlayer* self, void* edx);
    constexpr std::uint32_t kLocal = 1;
    GameLock lock(&self->lock);
    const std::uint32_t current = SetupType(GrowingSetupAt(self, index));
    if (current != type) {
        if (current == kLocal) {
            const std::uint32_t netId =
                GrowingSetupAt(self, index)->PlayerId();
            (self->value80)->KillPlayer(netId, 0);
        }
        (GrowingSetupAt(self, index))->SetType(type);
    }
    if (self->TeamLayoutKind() != team_layout::kPairsWithOption) {
        self->option2a = 0;
        self->by_clan = 0;
    }
}

// Purpose: How many human players (the local one included) the game being
// set up has.
std::uint32_t __fastcall GameSettings_HumanPlayerCount(GameSettings* self, void*) {
    GameLock lock(&self->lock);
    std::uint32_t count = 0;
    for (std::uint32_t i = 0; i < self->player_setups->length; ++i) {
        const std::uint32_t type = SetupType(SetupAt(self, i));
        if (type == kTypeHuman || type == kTypeLocal) {
            ++count;
        }
    }
    return count;
}

// Purpose: How many computer players the game being set up has.
std::uint32_t __fastcall GameSettings_ComputerPlayerCount(GameSettings* self, void*) {
    GameLock lock(&self->lock);
    std::uint32_t count = 0;
    for (std::uint32_t i = 0; i < self->player_setups->length; ++i) {
        if (SetupType(SetupAt(self, i)) == kTypeComputer) {
            ++count;
        }
    }
    return count;
}

// Purpose: Gives one team of the game being set up (the game launch
// dialog's player rows).
CTeam* __fastcall GameSettings_TeamAt(GameSettings* self, void*, std::int32_t index) {
    GameLock lock(&self->lock);
    return InlinedVectorAt(self->teams.get(), index, S3RE_CALL(kTeamCopyConstruct, CTeam_CopyConstruct),
                           S3RE_CALL(kTeamDestruct, CTeam_Destroy));
}

using CountFn = std::uint32_t(__fastcall*)(GameSettings* self, void* edx);
S3RE_HOOK(0x00435ac0, GameSettings_HumanPlayerCount, decltype(&GameSettings_HumanPlayerCount), Original_GameSettings_HumanPlayerCount,
          GameSettings_HumanPlayerCount);
S3RE_HOOK(0x00435ca0, GameSettings_ComputerPlayerCount, decltype(&GameSettings_ComputerPlayerCount), Original_GameSettings_ComputerPlayerCount,
          GameSettings_ComputerPlayerCount);
using TeamAtFn = decltype(&GameSettings_TeamAt);
S3RE_HOOK(0x00435680, GameSettings_TeamAt, TeamAtFn, Original_GameSettings_TeamAt, GameSettings_TeamAt);
S3RE_HOOK(0x00436b90, GameSettings_TeamLayoutKind, decltype(&GameSettings_TeamLayoutKind), Original_GameSettings_TeamLayoutKind,
          GameSettings_TeamLayoutKind);
using SetPlayerTypeFn = decltype(&GameSettings_SetPlayerType);
S3RE_HOOK(0x004347f0, GameSettings_SetPlayerType, SetPlayerTypeFn, Original_GameSettings_SetPlayerType,
          GameSettings_SetPlayerType);

}  // namespace s3re::game

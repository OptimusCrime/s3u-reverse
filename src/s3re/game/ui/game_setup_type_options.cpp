// Menus::priv::CGameSetupDialog::UpdateGameTypeOptions (0x004887d0;
// Dirk\netdialogs.cpp, wip/r19-part5). thiscall, no arguments; EAX is not
// used by the callers (ours leaves 0).
//
// Remembers the three game type flags (+0x31c4, +0x31c5, +0x31e2), probes
// setup kind 2 / index 4 (+0x31b8 = 2, +0x31bc = 4, ApplyTeamSetup
// 0x48a150) and decides from the result which of three options are
// possible (A, B, C, all true at first):
//   +0x31e2 set: A = B = false; +0x31c4 set: C = false;
//   team count +0x31c8 != 2: all false; otherwise, with P the players per
//   team vector (+0x31e8) and Q the computers per team vector (+0x3204),
//   all false when P[0] != P[1] (operator[] 0x428ee0; P[0]'s address taken
//   before P[1]'s index check), Q[0] != 0 or Q[1] != 0; A false when
//   P[0] > 1 or P[1] > 1; B false when P[1] < 2 (signed).
// Then, for the remembered flags: +0x31c4 was set: without +0x31c5, A sets
// +0x31c4; with it, B sets +0x31c4 and +0x31c5. +0x31e2 was set and C:
// sets +0x31e2. (So the flags are set again only where still possible;
// clearing them is ApplyTeamSetup's.)
// The index checks from Q[1] on are inlined copies of the vectors'
// operator[] (containers::Vector::At): Q[1] and P[0] grow an empty vector
// with resize 0x437fe0, the two P[1] with 0x429a00.

#include "containers/vector.h"
#include "game/call.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uint32_t kProbeKind = 2;
constexpr std::uint32_t kProbeIndex = 4;
constexpr std::int32_t kTwoTeams = 2;

}  // namespace

S3RE_METHOD(0x004887d0, CGameSetupDialog::UpdateGameTypeOptions);

// Purpose: Checks which game types the chosen map's team setup allows and
// sets the game type flags again where they are still possible.
void CGameSetupDialog::UpdateGameTypeOptions() {
    const bool hadTeams = by_clan != 0;
    const bool hadLadder = ladder != 0;
    const bool hadCoop = goods_objective != 0;
    bool optionA = true;
    bool optionB = true;
    bool optionC = true;
    team_setup = kProbeKind;
    team_variant = kProbeIndex;
    ApplyTeamSetup();
    if (goods_objective != 0) {
        optionA = false;
        optionB = false;
    }
    if (ladder != 0) {
        optionC = false;
    }
    if (team_count != kTwoTeams) {
        optionA = false;
        optionB = false;
        optionC = false;
    } else {
        containers::Vector<int>& players = this->humans_per_team;
        containers::Vector<int>& computers = this->computers_per_team;
        if (players.At(0) != players.At(1)) {
            optionA = optionB = optionC = false;
        }
        if (computers.At(0) != 0) {
            optionA = optionB = optionC = false;
        }
        if (computers.At(1) != 0) {
            optionA = optionB = optionC = false;
        }
        if (players.At(0) > 1) {
            optionA = false;
        }
        if (players.At(1) > 1) {
            optionA = false;
        }
        if (players.At(1) < 2) {
            optionB = false;
        }
    }
    // 0x488a5a
    if (hadLadder) {
        if (!hadTeams) {
            if (optionA) {
                ladder = 1;
            }
        } else if (optionB) {
            ladder = 1;
            by_clan = 1;
        }
    }
    if (hadCoop && optionC) {
        goods_objective = 1;
    }
}

}  // namespace s3re::game

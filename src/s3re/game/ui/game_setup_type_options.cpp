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

// Checks which game types the chosen map's team setup allows and sets the game type flags again where they are still
// possible.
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

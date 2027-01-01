#include "containers/vector.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::dialog;

// One line of the players-per-team update (0x487daf..0x48810b).
void UpdateTeamRow(CGameSetupDialog* self, std::int32_t row) {
    containers::Vector<int>& humans = self->humans_per_team;
    containers::Vector<int>& computers = self->computers_per_team;
    humans.At(row) = self->humans_default;
    if (self->single_player != 0) {
        // The player's own place in the first team.
        computers.At(row) = row == 0 ? std::max(humans.At(0) - 1, 0) : humans.At(row);
    } else if (row == 0) {
        computers.At(0) = std::min(computers.At(0), humans.At(0));
    } else {
        computers.At(row) = std::max(std::min(computers.At(row), humans.At(row) - 1), 0);
    }
}

// One line of the second up-down's update (0x488165..0x488274).
void UpdateSecondRow(CGameSetupDialog* self, std::int32_t row) {
    self->computers_per_team.At(row) =
        row == 0 ? std::min<int>(self->computers_default, self->humans_default - 1) : self->computers_default;
}

std::int32_t LineCount(CGameSetupDialog* self) { return static_cast<std::int32_t>(self->team_list.GetLineCount()); }

}  // namespace

S3RE_METHOD(0x00487d50, CGameSetupDialog::OnPlayersPerTeamChanged);

// The players-per-team setting (or the related second up-down) of the game setup dialog changed: every team's size and
// its second value are set from it, then the allowed game settings and the controls are refreshed.
std::uint32_t CGameSetupDialog::OnPlayersPerTeamChanged(s3re::game::ui::CScreenElement* sender) {
    const std::uint8_t updating = this->updating;
    if (updating != 0) {
        return updating;
    }
    ReadControls();
    if (sender == humans_updown.Element()) {
        for (std::int32_t row = 0; row < LineCount(this); ++row) {
            UpdateTeamRow(this, row);
        }
    } else if (sender == computers_updown.Element()) {
        for (std::int32_t row = 0; row < LineCount(this); ++row) {
            UpdateSecondRow(this, row);
        }
    }
    UpdateGameTypeOptions();
    return UpdateControls();
}

}  // namespace s3re::game

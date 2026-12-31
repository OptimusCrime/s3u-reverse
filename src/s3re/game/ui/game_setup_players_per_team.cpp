// Menus::priv::CGameSetupDialog::OnPlayersPerTeamChanged (0x00487d50;
// Dirk\netdialogs.cpp; a start Ghidra missed, wip/b1-part3:
// re/extra_functions.tsv). thiscall (sender) ret 4: the functor of two
// up-downs of the game setup dialog.
//
// While updating (+0x3250): AL = the flag (the rest of EAX the caller's).
// Otherwise ReadControls 0x488ac0, then by sender (the elements of the
// controls +0x24f8 and +0x2780, a null check on the control's address):
// - +0x24f8 (the players per team): for every line of the team list
//   (+0x2a08, CListView::GetLineCount 0x424580 read each time), with the
//   per-team vectors A (+0x31e8, the team sizes) and B (+0x3204), the
//   default size +0x31d0 and the flag +0x31b7:
//     A[row] = +0x31d0;
//     row 0, flag set:   B[0] = A[0] - 1, or 0 when that is negative;
//     row 0, flag clear: B[0] = min(B[0], A[0]);
//     other rows, flag set:   B[row] = A[row];
//     other rows, flag clear: B[row] = min(B[row], A[row] - 1), 0 when
//       that is negative;
//   (signed comparisons with 32-bit wrap-around). The accesses use the
//   out-of-line index check PtrVector::IndexCheck 0x428ee0, except the
//   last case's from its second step on: those are inline copies of it
//   that grow an empty vector with resize_437fe0 0x437fe0.
// - +0x2780 (the second up-down): for every line, row 0: B[0] =
//   min(+0x31d4, +0x31d0 - 1) (inline check, resize_437fe0); other rows:
//   B[row] = +0x31d4 (inline check growing with resize 0x429a00 and the
//   length clamped).
// - anything else: nothing.
// Then UpdateGameTypeOptions 0x4887d0, UpdateControls 0x488dc0 (EAX =
// its). No exception frame.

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

// Purpose: The players-per-team setting (or the related second up-down) of
// the game setup dialog changed: every team's size and its second value
// are set from it, then the allowed game settings and the controls are
// refreshed.
std::uint32_t CGameSetupDialog::OnPlayersPerTeamChanged(s3re::game::ui::CScreenElement* sender) {
    const std::uint8_t updating = this->updating;
    if (updating != 0) {
        return updating;  // AL; the rest of EAX is the caller's in the original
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

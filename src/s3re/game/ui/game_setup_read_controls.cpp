#include "game/ui/ui_dialog_setters.h"
#include "game/call.h"
#include "game/tables.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::dialog;

// The controls (elements of the dialog; only passed on as `this`).
constexpr std::uint32_t kColumnA = 1;
constexpr std::uint32_t kColumnB = 2;

std::uint32_t CellValue(CGameSetupDialog* self, std::int32_t team, std::uint32_t column) {
    const std::uint32_t row = self->TeamRow(team);
    auto* cell = self->team_list.GetCellUpDown(row, column);
    return static_cast<std::uint32_t>(cell->GetValue());
}

}  // namespace

S3RE_METHOD(0x00488ac0, CGameSetupDialog::ReadControls);

// Reads everything the player set in the game setup dialog (dropdowns, check boxes, up-downs, the game name and the
// per-team list) into the dialog's settings, before they are checked or used.
void CGameSetupDialog::ReadControls() {
    goods_choice = CDropdown_GetSelection(&goods_dropdown);
    timeout_choice = CDropdown_GetSelection(&timeout_dropdown);
    random_amazons = amazons_button.IsChecked();
    goods_objective = goods_objective_button.IsChecked();
    team_setup = CDropdown_GetSelection(&team_setup_dropdown);
    team_variant = CDropdown_GetSelection(&team_variant_dropdown);
    team_count = static_cast<std::uint32_t>(team_count_updown.GetValue());
    humans_default = static_cast<std::uint32_t>(humans_updown.GetValue());
    computers_default = static_cast<std::uint32_t>(computers_updown.GetValue());

    game_name = name_edit.GetText();

    // The per-team values (0x488c0c).
    humans_per_team.Clear();
    computers_per_team.Clear();
    for (std::int32_t team = 0; team < shown_team_count; ++team) {
        humans_per_team.Append(static_cast<int>(CellValue(this, team, kColumnA)));
        computers_per_team.Append(static_cast<int>(CellValue(this, team, kColumnB)));
    }
    const bool either = duel_button.IsChecked() != 0 || clan_button.IsChecked() != 0;
    ladder = either ? 1 : 0;
    by_clan = clan_button.IsChecked();
}

}  // namespace s3re::game

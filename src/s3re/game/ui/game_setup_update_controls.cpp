#include "containers/vector.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

// The dialog.

constexpr std::uint32_t kTextFreeSetup = 0x9008c;  // raw-ok: text id
constexpr std::uint32_t kTextsSetup1[] = {0x9007f, 0x90080, 0x90081, 0x900ab};
constexpr std::uint32_t kTextsSetup2[] = {0x90082, 0x90083, 0x90084, 0x90085, 0x90086};
constexpr std::uint32_t kTextTitleLocked = 0x90047;  // raw-ok: text id
constexpr std::uint32_t kTextTitle = 0x90048;        // raw-ok: text id
constexpr std::uint32_t kFrameCell = 0x2000d;
constexpr std::uint32_t kLineHeight = 0x18;

// The variants of the chosen kind of team setup.
containers::Vector<std::string> Variants(CGameSetupDialog* self) {
    containers::Vector<std::string> items;
    const auto append = [&](const auto& ids) {
        for (const std::uint32_t id : ids) {
            items.Append(self->graphics->Text(id));
        }
    };
    if (self->team_setup == 0) {
        if (self->team_setups.empty()) {
            items.Append(self->graphics->Text(kTextFreeSetup));
        }
        for (const auto& [index, name] : self->team_setups) {
            items.Append(name);
        }
    } else if (self->team_setup == 1) {
        append(kTextsSetup1);
    } else if (self->team_setup == 2) {
        append(kTextsSetup2);
    }
    return items;
}

// 0x48988d / 0x489a80: one team's cells.
void FillTeamRow(CGameSetupDialog* self, std::int32_t team, bool addLine) {
    auto* list = &self->team_list;
    if (addLine) {
        list->AddLine(kLineHeight, 0u);
    }
    list->SetCellFrame(self->TeamRow(team), 0u, kFrameCell, static_cast<std::uint32_t>(team * 2), 0u);
    const int humans = self->humans_per_team.At(team);
    list->SetCellUpDown(self->TeamRow(team), 1u, 1u, self->max_players, humans);
    list->GetCellUpDown(self->TeamRow(team), 1u)->SetEnabled(self->humans_locked == 0);

    // In a single player game the first team has the one human, all others are computers.
    const int most = humans - (team == 0 ? 1 : 0);
    list->SetCellUpDown(self->TeamRow(team), 2u, self->single_player != 0 ? most : 0, most,
                        self->computers_per_team.At(team));
    list->GetCellUpDown(self->TeamRow(team), 2u)->SetEnabled(self->computers_locked == 0);
}

}  // namespace

S3RE_METHOD(0x00488dc0, CGameSetupDialog::UpdateControls);

// Shows the game setup dialog's settings in its controls: the team setup and its variants, the team count and team
// sizes, the per-team table, the texts and the check boxes; controls the map or the host fixed are disabled.
void CGameSetupDialog::UpdateControls() {
    updating = 1;
    goods_dropdown.SetSelection(goods_choice);
    timeout_dropdown.SetSelection(timeout_choice);
    amazons_button.SetChecked(random_amazons);

    // 0x48973e: the dropdowns and up-downs.
    const bool locked = teams_locked != 0;
    team_variant_dropdown.SetItems(Variants(this));
    goods_dropdown.SetEnabled(!locked);
    team_setup_dropdown.SetSelection(team_setup);
    team_setup_dropdown.SetEnabled(teams_locked == 0);
    team_variant_dropdown.SetSelection(team_variant);
    team_variant_dropdown.SetEnabled(teams_locked == 0);
    team_count_updown.SetValue(static_cast<std::uint32_t>(team_count));
    team_count_updown.SetEnabled(humans_locked == 0);
    const std::int32_t count = team_count;
    const auto rounded = static_cast<std::int32_t>(static_cast<std::uint32_t>(team_count) + max_players - 1u);
    const std::int32_t perTeam = rounded / count;  // idiv
    humans_updown.SetRange(1u, static_cast<std::uint32_t>(perTeam));
    humans_updown.SetValue(humans_default);
    humans_updown.SetEnabled(humans_locked == 0);
    computers_updown.SetRange(0u, humans_default);
    computers_updown.SetValue(computers_default);
    computers_updown.SetEnabled(computers_locked == 0);
    name_edit.SetText(game_name);

    // 0x48985a: the team list.
    const bool rebuild = static_cast<std::uint32_t>(team_count) != static_cast<std::uint32_t>(shown_team_count);
    if (rebuild) {
        shown_team_count = static_cast<std::uint32_t>(team_count);
        team_list.RemoveAllLines();
    }
    for (std::int32_t team = 0; team < team_count; ++team) {
        FillTeamRow(this, team, rebuild);
    }

    // 0x489e7f: the texts.
    map_folder_text.SetText(map_name);
    map_name_text.SetText(graphics->Text(locked ? kTextTitleLocked : kTextTitle));
    const bool c4 = ladder != 0;
    goods_objective_button.SetChecked(goods_objective);
    fixed_setup_button.SetChecked(!c4 && goods_objective == 0);
    duel_button.SetChecked(ladder != 0 && by_clan == 0);
    clan_button.SetChecked(by_clan);
    updating = 0;
}

}  // namespace s3re::game

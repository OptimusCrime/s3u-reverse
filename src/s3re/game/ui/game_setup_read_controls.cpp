// Menus::priv::CGameSetupDialog::ReadControls (0x00488ac0;
// Dirk\netdialogs.cpp; b3-part4). thiscall, no arguments: copies the game
// setup dialog's controls into its settings fields.
//
// - dropdown selections (the adjustor thunk 0x422110 to
//   CListBox::GetSelection): +0x400 -> +0x31d8, +0xad0 -> +0x31dc;
// - check buttons (CButton::IsChecked 0x41a9a0, AL): +0x1318 -> byte
//   +0x31e0, +0x13ac -> byte +0x31e2;
// - dropdowns +0x14c8 -> +0x31b8, +0x1b58 -> +0x31bc;
// - up-downs (CUpDown::GetValue 0x422b80): +0x2270 -> +0x31c8 (the team
//   count), +0x24f8 -> +0x31d0, +0x2780 -> +0x31d4;
// - the game name: CEditControl::GetText 0x418a10 (edit +0x154) into a
//   local string, +0x3240 = it (assign_substr 0x401d60 (text, 0, npos)),
//   then the local erased inline (_Split 0x4020a0, memmove, _Grow
//   0x401f80, _Eos 0x401f60: msvc6 detail::Erase) and freed (_Tidy(true)
//   0x402170);
// - the per-team vector A (+0x31e8): resize(0) (0x429a00, its result
//   ignored), length = 0; the vector B (+0x3204) emptied inline: its block
//   freed (operator delete, also when null), filled = min(filled, 0)
//   (signed), data, capacity and length 0;
// - for each team row i from 0 up to +0x31cc (signed, read each time): A
//   gets the up-down value of the list view +0x2a08's cell
//   (CListView::GetCellUpDown 0x425030(TeamRow 0x488ab0(i), 1); the
//   original pushes the column before calling TeamRow) appended
//   (PtrVector::insertAt 0x428d10 at A's length), B gets the value of the
//   cell (i, 2) appended inline (the same inline append as
//   OnTeamCountChanged's, game_setup_team_count.cpp);
// - byte +0x31c4 = IsChecked(+0x11f0) || IsChecked(+0x1284) (the second
//   only read when the first is clear), byte +0x31c5 = IsChecked(+0x1284).
//   No result: no caller reads EAX.
// Unwinding (funcinfo 0x679188, 2 states): only the local string, mirrored
// in a __finally (ReadGameName). The inlined erase is msvc6::detail::Erase
// (same effect).

#include "game/call.h"
#include "game/tables.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"
#include "msvc6/string.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// The functions called here.
namespace s3re::msvc6 {
void AdjustorThunk_422110();  // 0x422110
}  // namespace s3re::msvc6

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/crt_heap.cpp
std::uint32_t Crt_OperatorDelete(void* block);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here.
// watcom/ptr_vector.cpp
// watcom/vector_insert.cpp
std::uint32_t WordVectorInsertAt(VectorBase* self, std::int32_t index, const void* value);
}  // namespace s3re::watcom

namespace s3re::game {
std::uint32_t CDropdown_GetSelection(CDropdown* self);  // ui/ui_dialog_setters.cpp

// Our replacements called here.
// ai/ai_constant_slots.cpp
void NoOp();
// ui/menu_dialog_members.cpp
// ui/ui_dialog_setters.cpp
// ui/ui_list_selection.cpp
// ui/ui_text_getters.cpp

namespace {

using namespace ui::dialog;
using msvc6::String;

// The controls (elements of the dialog; only passed on as `this`).
constexpr std::uint32_t kColumnA = 1;
constexpr std::uint32_t kColumnB = 2;

std::uint32_t CellValue(CGameSetupDialog* self, std::int32_t team, std::uint32_t column) {
    const std::uint32_t row = self->TeamRow(team);
    auto* cell =
        self->team_list.GetCellUpDown(row, column);
    return static_cast<std::uint32_t>(cell->GetValue());
}

}  // namespace

S3RE_METHOD(0x00488ac0, CGameSetupDialog::ReadControls);

// Purpose: reads everything the player set in the game setup dialog
// (dropdowns, check boxes, up-downs, the game name and the per-team list)
// into the dialog's settings, before they are checked or used.
void CGameSetupDialog::ReadControls() {
    goods_choice = CDropdown_GetSelection(&goods_dropdown);
    timeout_choice = CDropdown_GetSelection(&timeout_dropdown);
    random_amazons =
        static_cast<std::uint8_t>(amazons_button.IsChecked());
    goods_objective =
        static_cast<std::uint8_t>(goods_objective_button.IsChecked());
    team_setup = CDropdown_GetSelection(&team_setup_dropdown);
    team_variant = CDropdown_GetSelection(&team_variant_dropdown);
    team_count = static_cast<std::uint32_t>(team_count_updown.GetValue());
    humans_default = static_cast<std::uint32_t>(humans_updown.GetValue());
    computers_default = static_cast<std::uint32_t>(computers_updown.GetValue());

    name_edit.GetText(&game_name);

    // The per-team values (0x488c0c).
    humans_per_team.Clear();
    computers_per_team.Clear();
    for (std::int32_t team = 0; team < shown_team_count; ++team) {
        humans_per_team.Append(static_cast<int>(CellValue(this, team, kColumnA)));
        computers_per_team.Append(static_cast<int>(CellValue(this, team, kColumnB)));
    }
    const bool either = static_cast<std::uint8_t>(duel_button.IsChecked()) != 0 ||
                        static_cast<std::uint8_t>(clan_button.IsChecked()) != 0;
    ladder = either ? 1 : 0;
    by_clan = clan_button.IsChecked();
}

}  // namespace s3re::game

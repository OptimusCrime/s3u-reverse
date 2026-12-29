// Menus::priv::CGameSetupDialog::UpdateControls (0x00488dc0;
// Dirk\netdialogs.cpp, r20-part4). thiscall (), no arguments, no result
// (EAX left over).
//
// Fills the game setup dialog's controls from its fields (+0x3250 set
// meanwhile, so the controls' notifications don't read them back):
//   a local WCValOrderedVector<String> (capacity 10, step 5; 0x414510,
//     vtable 0x655440; EH state 0) and an iterator over the party setups'
//     names +0x3254 (0x499600, vtable 0x658118; state 1);
//   the dropdowns +0x400 / +0xad0 = +0x31d8 / +0x31dc, the check box
//     +0x1318 = +0x31e0;
//   the list emptied (resize 0x40a580(0), length 0), then filled by the team
//     setup +0x31b8: 0: the text 0x9008c without party setups (+0x32c8 = 0),
//     else the party setups' names; 1: the texts 0x9007f, 0x90080, 0x90081,
//     0x900ab; 2: 0x90082..0x90086 (each through two temporaries, EH
//     states 2..53, five per text); the variants dropdown +0x1b58 gets the
//     list (CDropdown::SetItems 0x4221d0);
//   the dropdowns +0x400, +0x14c8 (= +0x31b8), +0x1b58 (= +0x31bc) enabled
//     unless +0x31b4 (vtable slot 0); the up-downs +0x2270 (team count
//     +0x31c8), +0x24f8 (range 1 .. ceil(+0x31c0 / +0x31c8), value +0x31d0)
//     enabled unless +0x31b5, +0x2780 (range 0 .. +0x31d0, value +0x31d4)
//     unless +0x31b6; the edit +0x154 = +0x3240;
//   the team list +0x2a08: rebuilt (RemoveAllLines, a line of height 0x18
//     per team) when the team count differs from +0x31cc (then stored),
//     else only refilled: per team a frame cell, the up-down in column 1
//     (1 .. +0x31c0, value A[i] = +0x31e8) and in column 2 (B[i] = +0x3204
//     with the bounds by +0x31b7: A[i] .. A[i], or 0 .. A[i]; for the first
//     team one less: A[0]-1); the up-downs enabled unless +0x31b5 / +0x31b6
//     (the original inlines some of the vectors' index checks, the same as
//     0x428ee0);
//   the static texts +0x2ec = +0x3230 and +0x374 = the text 0x90047 if
//     +0x31b4 else 0x90048 (strings by value; states 54..59);
//   the check boxes +0x13ac = +0x31e2, +0x115c = !+0x31c4 && !+0x31e2,
//     +0x11f0 = +0x31c4 && !+0x31c5, +0x1284 = +0x31c5;
//   +0x3250 cleared, the iterator and the list destroyed (inline; state 60).
//   Unwinding: funcinfo of 0x63e988 (61 states, below).

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "watcom/value_vectors.h"
#include "game/call.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "msvc6/string.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/crt_heap.cpp
std::uint32_t Crt_OperatorDelete(void* block);
// msvc6/deleting_destructors.cpp
s3re::msvc6::String* ScalarDeletingDestructor_44e300(s3re::msvc6::String* self, std::uint32_t flags);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here.
struct SkipListIterBase;
// watcom/vectors_*.cpp
// watcom/list_iterators.cpp
std::uint32_t SkipListIter_Increment(SkipListIterBase* self);
void WCIterExcept_Destroy(::s3re::watcom::WCIterExcept* self);
void WCSkipNonTempBase_Destroy(::s3re::watcom::WCExcept* self);
// watcom/string_vector.cpp
std::uint32_t StringVectorDestructor_409d50(VectorBase* self);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here.
// ai/ai_constant_slots.cpp
void NoOp();
// graphics/graphics_helpers.cpp
// ui/menu_dialog_members.cpp
// ui/string_dict_iter_value.cpp
msvc6::String* StringDictIter_Value(const watcom::SkipListIterBase* self, msvc6::String* result);
// ui/ui_dialog_setters.cpp
// ui/ui_dropdown_text.cpp
// ui/ui_list_items.cpp
// ui/ui_list_selection.cpp
// ui/ui_list_view_cells.cpp
// ui/ui_list_view_lines.cpp
// ui/ui_list_view_setters.cpp
// ui/ui_static_text.cpp
void CStaticText_SetText(ui::CStaticText* self, msvc6::String text);

namespace {

using msvc6::String;

// The dialog.

constexpr std::uint32_t kTextFreeSetup = 0x9008c;  // raw-ok: text id
constexpr std::uint32_t kTextsSetup1[] = {0x9007f, 0x90080, 0x90081, 0x900ab};
constexpr std::uint32_t kTextsSetup2[] = {0x90082, 0x90083, 0x90084, 0x90085, 0x90086};
constexpr std::uint32_t kTextTitleLocked = 0x90047;  // raw-ok: text id
constexpr std::uint32_t kTextTitle = 0x90048;  // raw-ok: text id
constexpr std::uint32_t kFrameCell = 0x2000d;
constexpr std::uint32_t kLineHeight = 0x18;
constexpr std::uint32_t kAll = 0xffffffffu;

const char* Text(CGameSetupDialog* self, std::uint32_t id) {
    return self->graphics->TextAddress(id, kAll);
}

// Slot 0 of a control: enables or disables it.
void Enable(ui::CControl* control, bool enable) {
    control->SetEnabled(enable ? 1 : 0);
}

// The variants of the chosen kind of team setup.
watcom::WCValOrderedVector<String> Variants(CGameSetupDialog* self) {
    watcom::WCValOrderedVector<String> items;
    const auto append = [&](const auto& ids) {
        for (const std::uint32_t id : ids) {
            items.Append(String(Text(self, id)));
        }
    };
    if (self->team_setup == 0) {
        if (self->team_setups.count == 0) {
            items.Append(String(Text(self, kTextFreeSetup)));
        }
        for (watcom::WCValSkipListDictIter<int, String> setup(self->team_setups); ++setup != 0;) {
            items.Append(*setup.Entry().Value());
        }
    } else if (self->team_setup == 1) {
        append(kTextsSetup1);
    } else if (self->team_setup == 2) {
        append(kTextsSetup2);
    }
    return items;
}

std::uint32_t Row(CGameSetupDialog* self, std::int32_t team) {
    return self->TeamRow(team);
}

// 0x48988d / 0x489a80: one team's cells.
void FillTeamRow(CGameSetupDialog* self, std::int32_t team, bool addLine) {
    auto* list = &self->team_list;
    if (addLine) {
        list->AddLine(kLineHeight, 0u);
    }
    list->SetCellFrame(Row(self, team), 0u, kFrameCell, static_cast<std::uint32_t>(team * 2), 0u);
    const int humans = self->humans_per_team.Checked(team);
    list->SetCellUpDown(Row(self, team), 1u, 1u, self->max_players, humans);
    Enable(list->GetCellUpDown(Row(self, team), 1u), self->humans_locked == 0);

    // In a single player game the first team has the one human, all others are computers.
    const int most = humans - (team == 0 ? 1 : 0);
    list->SetCellUpDown(Row(self, team), 2u, self->single_player != 0 ? most : 0, most,
                        self->computers_per_team.Checked(team));
    Enable(list->GetCellUpDown(Row(self, team), 2u), self->computers_locked == 0);
}

void SetChecked(CButton& box, bool checked) {
    box.SetChecked(static_cast<std::uint32_t>(checked ? 1 : 0));
}

}  // namespace

S3RE_METHOD(0x00488dc0, CGameSetupDialog::UpdateControls);

// Purpose: Shows the game setup dialog's settings in its controls: the
// team setup and its variants, the team count and team sizes, the per-team
// table, the texts and the check boxes; controls the map or the host fixed
// are disabled.
std::uint32_t CGameSetupDialog::UpdateControls() {
    updating = 1;
    goods_dropdown.SetSelection(goods_choice);
    timeout_dropdown.SetSelection(timeout_choice);
    amazons_button.SetChecked(static_cast<std::uint32_t>(random_amazons));

    // 0x48973e: the dropdowns and up-downs.
    const bool locked = teams_locked != 0;
    team_variant_dropdown.SetItems(Variants(this).Plain());
    Enable(&goods_dropdown, !locked);
    team_setup_dropdown.SetSelection(team_setup);
    Enable(&team_setup_dropdown, teams_locked == 0);
    team_variant_dropdown.SetSelection(team_variant);
    Enable(&team_variant_dropdown, teams_locked == 0);
    team_count_updown.SetValue(static_cast<std::uint32_t>(team_count));
    Enable(&team_count_updown, humans_locked == 0);
    const std::int32_t count = team_count;
    const auto rounded = static_cast<std::int32_t>(static_cast<std::uint32_t>(team_count) + max_players - 1u);
    const std::int32_t perTeam = rounded / count;  // idiv
    humans_updown.SetRange(1u, static_cast<std::uint32_t>(perTeam));
    humans_updown.SetValue(humans_default);
    Enable(&humans_updown, humans_locked == 0);
    computers_updown.SetRange(0u, humans_default);
    computers_updown.SetValue(computers_default);
    Enable(&computers_updown, computers_locked == 0);
    name_edit.SetText(&game_name);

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
    CStaticText_SetText(&map_folder_text, map_name);
    CStaticText_SetText(&map_name_text, Text(this, locked ? kTextTitleLocked : kTextTitle));
    const bool c4 = ladder != 0;
    goods_objective_button.SetChecked(static_cast<std::uint32_t>(goods_objective));
    SetChecked(fixed_setup_button, !c4 && goods_objective == 0);
    SetChecked(duel_button, ladder != 0 && by_clan == 0);
    clan_button.SetChecked(static_cast<std::uint32_t>(by_clan));
    updating = 0;

    // 0x48a0d0: the iterator and the list destroyed (inline).
    return 0;
}

}  // namespace s3re::game

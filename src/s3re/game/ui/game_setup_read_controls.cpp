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
#include "watcom/vector_base.h"
#include "game/tables.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/ui_control_fields.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "watcom/ptr_vector.h"
#include "watcom/value_vectors.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// The functions called here.
namespace s3re::msvc6 {
void __cdecl AdjustorThunk_422110();  // 0x422110
}  // namespace s3re::msvc6

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
// msvc6/string.cpp
String* __fastcall String_AssignSubstr(String* self, void*, const String* x, std::uint32_t pos, std::uint32_t n);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
// watcom/vector_insert.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, const void* value);
}  // namespace s3re::watcom

namespace s3re::game {
std::uint32_t __fastcall CDropdown_GetSelection(CDropdown* self, void*);  // ui/ui_dialog_setters.cpp

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// ui/menu_dialog_members.cpp
// ui/ui_dialog_setters.cpp
std::uint8_t __fastcall CButton_IsChecked(CButton* self, void*);
// ui/ui_list_selection.cpp
// ui/ui_text_getters.cpp
msvc6::String* __fastcall CEditControl_GetText(ui::CEditControl* self, void*, msvc6::String* result);

namespace {

using namespace ui::dialog;
using msvc6::String;
using watcom::PtrVector;

S3RE_CODE_CONSTANT std::uintptr_t kGetSelectionThunk = S3RE_CODE(0x00422110, AdjustorThunk_422110);  // adjustor thunk to CListBox::GetSelection
constexpr std::uintptr_t kIsChecked = 0x0041a9a0;          // CButton::IsChecked
constexpr std::uintptr_t kVectorError = 0x0059f200;        // NoOp (the library's error hook)

// The controls (elements of the dialog; only passed on as `this`).
constexpr std::uint32_t kColumnA = 1;
constexpr std::uint32_t kColumnB = 2;

std::uint32_t* Entry(const PtrVector* v, std::int32_t index) { return v->Words() + index; }

// The inlined clear of B (0x488c1d).
void ClearInline(PtrVector* v) {
    const std::int32_t keep = v->filled < 0 ? v->filled : 0;
    msvc6::GameOperatorDelete(v->Words());
    v->filled = keep;
    v->data = 0;
    v->capacity = 0;
    v->length = 0;
}

// The inlined append of B (0x488cb0), as OnTeamCountChanged's 0x48711f.
void AppendInline(PtrVector* v, const std::uint32_t& step, std::uint32_t value) {
    std::int32_t at = static_cast<std::int32_t>(v->length);
    if (at < 0) {
        watcom::ErrorHook(v);
        at = 0;
    }
    if (v->length == v->capacity) {
        watcom::ErrorHook(v);
        if (step == 0) {
            return;
        }
        const std::uint32_t grown = v->capacity + step;
        if (v->Resize(grown) == 0) {
            return;
        }
        if (v->length > grown) {
            v->length = grown;
        }
    }
    const std::int32_t length = static_cast<std::int32_t>(v->length);
    if (at == length) {
        std::uint32_t* const to = Entry(v, at);
        if (to != nullptr) {
            *to = value;
        }
    } else {
        std::uint32_t* const last = Entry(v, length);
        if (last != nullptr) {
            *last = last[-1];
        }
        for (std::int32_t k = length - 2; k >= at; --k) {
            *Entry(v, k + 1) = *Entry(v, k);
        }
        *Entry(v, at) = value;
    }
    v->length += 1;
    v->filled += 1;
}

// The game name (0x488b77), with the original's EH states (funcinfo
// 0x679188): an exception in the assign (state 0) destroys the local
// (~string 0x401b60), one in the inlined erase (state 1) frees it
// (_Tidy(true) 0x401d20).
void ReadGameName(CGameSetupDialog* self, CGameSetupDialog* dialog) {
    String text;
    std::memset(&text, 0, sizeof(text));
    volatile int state = -1;
    S3RE_TRY {
        const msvc6::String* const got = self->name_edit.GetText(&text);
        state = 0;
        dialog->game_name.AssignSubstr(got, 0u, msvc6::detail::Npos());
        state = 1;
        msvc6::detail::Erase(&text, 0, msvc6::detail::Npos());
        state = -1;
        text.Tidy(1u);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            if (state == 0) {
                text.Destroy();  // 0x63e780
            } else if (state == 1) {
                text.TidyFree();  // 0x63e788
            }
        }
    } S3RE_END;
}

std::uint32_t CellValue(CGameSetupDialog* self, std::int32_t team, std::uint32_t column) {
    const std::uint32_t row = self->TeamRow(team);
    auto* cell =
        self->team_list.GetCellUpDown(row, column);
    return static_cast<std::uint32_t>(cell->GetValue());
}

}  // namespace

void __fastcall CGameSetupDialog_ReadControls(CGameSetupDialog* self, void* edx);
using ReadControlsFn = decltype(&CGameSetupDialog_ReadControls);

S3RE_HOOK(0x00488ac0, CGameSetupDialog_ReadControls, ReadControlsFn, Original_CGameSetupDialog_ReadControls,
          CGameSetupDialog_ReadControls);

// Purpose: reads everything the player set in the game setup dialog
// (dropdowns, check boxes, up-downs, the game name and the per-team list)
// into the dialog's settings, before they are checked or used.
void __fastcall CGameSetupDialog_ReadControls(CGameSetupDialog* self, void*) {
    auto* dialog = self;
    dialog->goods_choice = S3RE_CALL(kGetSelectionThunk, CDropdown_GetSelection)(&self->goods_dropdown, nullptr);
    dialog->timeout_choice = S3RE_CALL(kGetSelectionThunk, CDropdown_GetSelection)(&self->timeout_dropdown, nullptr);
    dialog->random_amazons =
        static_cast<std::uint8_t>(self->amazons_button.IsChecked());
    dialog->goods_objective =
        static_cast<std::uint8_t>(self->goods_objective_button.IsChecked());
    dialog->team_setup = S3RE_CALL(kGetSelectionThunk, CDropdown_GetSelection)(&self->team_setup_dropdown, nullptr);
    dialog->team_variant = S3RE_CALL(kGetSelectionThunk, CDropdown_GetSelection)(&self->team_variant_dropdown, nullptr);
    dialog->team_count = static_cast<std::uint32_t>(self->team_count_updown.GetValue());
    dialog->humans_default = static_cast<std::uint32_t>(self->humans_updown.GetValue());
    dialog->computers_default = static_cast<std::uint32_t>(self->computers_updown.GetValue());

    ReadGameName(self, dialog);

    // The per-team values (0x488c0c).
    dialog->humans_per_team.Plain()->Resize(0u);
    dialog->humans_per_team.length = 0;
    ClearInline(dialog->computers_per_team.Plain());
    for (std::int32_t team = 0; team < dialog->shown_team_count; ++team) {
        std::uint32_t valueA = CellValue(self, team, kColumnA);
        watcom::IntVectorOf(dialog->humans_per_team.Plain())->InsertAt(dialog->humans_per_team.length, &valueA);
        AppendInline(dialog->computers_per_team.Plain(), dialog->computers_per_team.grow,
                     CellValue(self, team, kColumnB));
    }

    // The two check boxes (0x488d63).
    const bool either = static_cast<std::uint8_t>(self->duel_button.IsChecked()) != 0 ||
                        static_cast<std::uint8_t>(self->clan_button.IsChecked()) != 0;
    dialog->ladder = either ? 1 : 0;
    dialog->by_clan = self->clan_button.IsChecked();
}

}  // namespace s3re::game

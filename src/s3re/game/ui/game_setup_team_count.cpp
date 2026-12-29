// Menus::priv::CGameSetupDialog::OnTeamCountChanged (0x00487030;
// Dirk\netdialogs.cpp; a start Ghidra missed, wip/b1-part3:
// re/extra_functions.tsv). thiscall (a) ret 4: the functor of the team
// count up-down of the game setup dialog.
//
// While the dialog fills its controls itself (+0x3250 set): nothing, AL =
// the flag (the rest of EAX is the caller's). Otherwise:
// - ReadControls 0x488ac0 (the controls into the fields; the team count
//   +0x31c8 among them);
// - the per-team vector A (+0x31e8) resized to the team count
//   (PtrVector::resize 0x429a00; when it succeeds, its length clamped to
//   the count, unsigned);
// - the vector B (+0x3204) resized to the team count inline (0x48706e):
//   a new block of count entries (none for 0; operator new failing: the
//   library's error hook NoOp 0x59f200 and B stays as it was) gets the
//   first min(filled, count) entries (signed), the old block is freed,
//   filled = that, capacity = count, the length clamped (unsigned);
// - for i from +0x31cc up to the team count (signed, the count read each
//   time): A gets +0x31d0 appended (PtrVector::insertAt 0x428d10 at its
//   length) and B gets +0x31d4 appended inline (0x48711f: a negative length
//   calls NoOp and inserts at 0; a full vector calls NoOp and grows by its
//   step +0x18 through resize (step 0 or a failed resize: nothing
//   appended; the length clamped to the new capacity); then the entries
//   from the insert position up move one place and the value is stored;
//   length and filled + 1);
// - UpdateGameTypeOptions 0x4887d0, UpdateControls 0x488dc0 (EAX = its).
// No exception frame.

#include "game/call.h"
#include "watcom/vector_base.h"
#include "game/tables.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "hooks.h"
#include "watcom/ptr_vector.h"
#include "watcom/value_vectors.h"
#include "msvc6/game_heap.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
std::uint32_t __cdecl Crt_OperatorDelete(void* block);
void* __cdecl Crt_OperatorNew(std::uint32_t size);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
// watcom/vector_insert.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, const void* value);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// ui/game_setup_read_controls.cpp
// ui/game_setup_type_options.cpp
// ui/game_setup_update_controls.cpp

namespace {

using namespace ui::dialog;
using watcom::PtrVector;

constexpr std::uintptr_t kReadControls = 0x00488ac0;          // CGameSetupDialog::ReadControls
constexpr std::uintptr_t kUpdateGameTypeOptions = 0x004887d0;  // CGameSetupDialog::UpdateGameTypeOptions
constexpr std::uintptr_t kUpdateControls = 0x00488dc0;         // CGameSetupDialog::UpdateControls
constexpr std::uintptr_t kVectorError = 0x0059f200;            // NoOp (the library's error hook)

std::uint32_t* Entry(const PtrVector* v, std::int32_t index) { return v->Words() + index; }

// resize(n) and the length clamped (0x48705a).
void ResizeA(PtrVector* v, std::uint32_t n) {
    if (v->Resize(n) != 0 && v->length > n) {
        v->length = n;
    }
}

// The inlined resize of B (0x48706e).
void ResizeInline(PtrVector* v, std::uint32_t n) {
    const std::int32_t keep = v->filled < static_cast<std::int32_t>(n) ? v->filled : static_cast<std::int32_t>(n);
    std::uint32_t* block = nullptr;
    if (n != 0) {
        block = static_cast<std::uint32_t*>(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew)(n * 4));
        if (block == nullptr) {
            watcom::ErrorHook(v);
            return;
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            std::uint32_t* const to = block + i;
            if (to != nullptr) {
                *to = *Entry(v, i);
            }
        }
    }
    msvc6::GameOperatorDelete(v->Words());
    v->filled = keep;
    v->data = block;
    v->capacity = n;
    if (v->length > n) {
        v->length = n;
    }
}

// The inlined append of B (0x48711f).
void AppendInline(PtrVector* v, std::uint32_t step, std::uint32_t value) {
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

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_OnTeamCountChanged(CGameSetupDialog* self, void* edx, std::uintptr_t a);
using OnTeamCountChangedFn = decltype(&CGameSetupDialog_OnTeamCountChanged);

S3RE_HOOK(0x00487030, CGameSetupDialog_OnTeamCountChanged, OnTeamCountChangedFn,
          Original_CGameSetupDialog_OnTeamCountChanged, CGameSetupDialog_OnTeamCountChanged);

// Purpose: The team count of the game setup dialog changed: the per-team
// lists get one entry per team (new teams with the default values), then
// the allowed game settings and the controls are refreshed.
std::uint32_t __fastcall CGameSetupDialog_OnTeamCountChanged(CGameSetupDialog* self, void*, std::uintptr_t) {
    auto* dialog = self;
    if (dialog->updating != 0) {
        return dialog->updating;  // AL; the rest of EAX is the caller's in the original
    }
    self->ReadControls();
    ResizeA(dialog->humans_per_team.Plain(), static_cast<std::uint32_t>(dialog->team_count));
    ResizeInline(dialog->computers_per_team.Plain(), static_cast<std::uint32_t>(dialog->team_count));
    for (std::int32_t i = dialog->shown_team_count; i < dialog->team_count; ++i) {
        watcom::IntVectorOf(dialog->humans_per_team.Plain())
            ->InsertAt(dialog->humans_per_team.length, &dialog->humans_default);
        AppendInline(dialog->computers_per_team.Plain(), dialog->computers_per_team.grow, dialog->computers_default);
    }
    self->UpdateGameTypeOptions();
    return self->UpdateControls();
}

}  // namespace s3re::game

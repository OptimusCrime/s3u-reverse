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
#include "game/tables.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// msvc6/crt_heap.cpp
void* Crt_OperatorNew(std::uint32_t size);
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using namespace ui::dialog;

}  // namespace

S3RE_METHOD(0x00487030, CGameSetupDialog::OnTeamCountChanged);

// Purpose: The team count of the game setup dialog changed: the per-team
// lists get one entry per team (new teams with the default values), then
// the allowed game settings and the controls are refreshed.
std::uint32_t CGameSetupDialog::OnTeamCountChanged(ui::CScreenElement*) {
    auto* dialog = this;
    if (dialog->updating != 0) {
        return dialog->updating;  // AL; the rest of EAX is the caller's in the original
    }
    ReadControls();
    const auto teams = static_cast<std::uint32_t>(dialog->team_count);
    dialog->humans_per_team.Shorten(teams);
    dialog->computers_per_team.Shorten(teams);
    for (std::int32_t i = dialog->shown_team_count; i < dialog->team_count; ++i) {
        dialog->humans_per_team.Append(dialog->humans_default);
        dialog->computers_per_team.Append(dialog->computers_default);
    }
    UpdateGameTypeOptions();
    return UpdateControls();
}

}  // namespace s3re::game

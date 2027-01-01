#include "game/call.h"
#include "game/tables.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::dialog;

}  // namespace

S3RE_METHOD(0x00487030, CGameSetupDialog::OnTeamCountChanged);

// The team count of the game setup dialog changed: the per-team lists get one entry per team (new teams with the
// default values), then the allowed game settings and the controls are refreshed.
std::uint32_t CGameSetupDialog::OnTeamCountChanged(ui::CScreenElement*) {
    auto* dialog = this;
    if (dialog->updating != 0) {
        return dialog->updating;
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

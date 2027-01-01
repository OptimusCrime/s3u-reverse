#include "containers/vector.h"
#include "game/call.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using namespace ui::dialog;

}  // namespace

S3RE_METHOD(0x00486ea0, CGameSetupDialog::OnTeamSetupSelected);

// A dropdown of the game setup dialog changed: reads the controls into the settings, switches the team mode for the
// team setup dropdown, applies the team setup and refreshes the controls (not while the dialog is locked).
std::uint32_t CGameSetupDialog::OnTeamSetupSelected(s3re::game::ui::CScreenElement* element, std::uint32_t) {
    containers::Vector<std::string> unused;
    if (updating == 0) {
        ReadControls();
        if (element == team_setup_dropdown.Element()) {
            team_variant = 0;
            if (single_player != 0 && team_setup == 1) {
                team_variant = 1;
            }
        }
        ApplyTeamSetup();
        UpdateControls();
    }
    return 0;
}

}  // namespace s3re::game

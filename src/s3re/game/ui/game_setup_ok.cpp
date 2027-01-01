#include "game/call.h"
#include "game/framework/critical_section.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_new_game.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <utility>

namespace s3re::game {

namespace {

constexpr std::uint32_t kPromptSinglePlayer = 10;
constexpr std::uint32_t kPromptFreeGame = 11;
constexpr std::int32_t kNoTeamValue = -1;
constexpr std::uint32_t kCommandClose = 2;

// "Save\Multi": continues a saved multiplayer game; true when it can't be loaded.
bool LoadSavedGame(const CGameSetupDialog& dialog) {
    const std::string path = g_gameFolder.get() + texts::kSaveMultiPath.c_str() + dialog.map_name;
    return g_gameSettings.get().LoadSaveGame(&path, 1u) != 0;
}

void StartNewGame(CGameSetupDialog& dialog) {
    const std::int32_t setup = (dialog.team_setup == 0 && !dialog.team_setups.empty())
                                   ? static_cast<std::int32_t>(dialog.team_variant)
                                   : kNoTeamValue;
    const std::string path = dialog.map_folder + texts::kBackslash.c_str() + dialog.map_name;
    tooling::GameSettings_NewGameWithTooling(
        &g_gameSettings.get(), dialog.single_player == 0 ? 1 : 0, dialog.ladder, dialog.by_clan, dialog.humans_per_team,
        dialog.computers_per_team, std::move(dialog.map_file), &path, setup, dialog.goods_choice, dialog.timeout_choice,
        dialog.random_amazons, dialog.goods_objective, dialog.ngo_minutes);
}

// The network session of a multiplayer game (without a password).
void CreateSession(const CGameSetupDialog& dialog) {
    const std::string noPassword;
    if (dialog.shared->online != 0) {
        dialog.shared->RequestCreateSessionTCP(&dialog.game_name, &noPassword);
    } else {
        dialog.shared->RequestCreateSession(&dialog.game_name, &noPassword);
    }
}

}  // namespace

S3RE_METHOD(0x00488300, CGameSetupDialog::OnOk);

// The OK button of the game setup dialog: checks the settings and the CD, then starts the new (or saved) multiplayer
// game and asks the net thread to host it, and closes the dialog.
void CGameSetupDialog::OnOk(ui::CScreenElement*) {
    if (static_cast<std::uint8_t>(Validate()) == 0) {
        return;
    }
    ReadControls();
    const GameLock locked(shared->GetLock());
    const std::uint32_t cd = single_player != 0 ? kPromptSinglePlayer : kPromptFreeGame + (random_amazons != 0 ? 1 : 0);
    if (draw_thread->PromptForCD(cd, 1u).empty()) {
        return;
    }
    if (map_folder == g_mapDirSavedMulti) {
        if (LoadSavedGame(*this)) {
            return;
        }
    } else {
        StartNewGame(*this);
    }
    if (single_player == 0) {
        CreateSession(*this);
    }
    Element()->PostCommand(kCommandClose, 0u);
}

}  // namespace s3re::game

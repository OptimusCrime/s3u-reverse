#include "game/framework/critical_section.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/enums/races.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "game/debug_log.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using namespace ui::dialog;

constexpr int kCdGame = 10;  // the Settlers III CD
constexpr int kCdMultiplayer = 11;
constexpr int kCdAmazons = 13;  // the Amazons add-on's CD
constexpr int kRandomRace = 0xff;
constexpr int kPromptRetry = 1;  // PromptForCD's third argument
constexpr int kCommandStartGame = 10;
constexpr int kNetStateStartGame = 6;

// The CD to ask for.
int RequiredCd() {
    if (g_gameSettings.IsMultiplayer()) {
        return kCdMultiplayer;
    }
    bool amazons = false;
    for (int i = 0; i < g_gameSettings.PlayerCount(); ++i) {
        if (g_gameSettings.PlayerSetup(i)->Race() == static_cast<std::uint32_t>(Race::Amazon)) {
            amazons = true;
        } else if (g_gameSettings.PlayerSetup(i)->Race() == kRandomRace && (g_config.HasAmazons() & 0xff) != 0) {
            amazons = true;
        }
    }
    return amazons ? kCdAmazons : kCdGame;
}

}  // namespace

S3RE_METHOD(0x0048c590, CGameLaunchDialog::OnStartGame);

// The game launch dialog's start button: when every player is ready, asks for the CD the game needs (the Amazons
// add-on's when an Amazon may play) and starts the game unless the player cancels.
void CGameLaunchDialog::OnStartGame(ui::CScreenElement*) {
    if (!CanStartGame()) {
        return;
    }
    const int cd = RequiredCd();
    DebugLog(texts::kRequiringCdLog, cd);
    if (draw_thread->PromptForCD(cd, kPromptRetry).empty()) {
        return;
    }
    if (in_lobby != 0) {
        Element()->PostCommand(kCommandStartGame, 0u);
        return;
    }
    const GameLock locked(shared->GetLock());
    shared->requested_state = kNetStateStartGame;
}

}  // namespace s3re::game

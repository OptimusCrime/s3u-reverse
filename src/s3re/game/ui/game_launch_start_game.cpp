#include "game/framework/critical_section.h"
#include "game/call.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/enums/races.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/inline_message_kit.h"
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

constexpr std::uint32_t kCdGame = 10;  // the Settlers III CD
constexpr std::uint32_t kCdMultiplayer = 11;
constexpr std::uint32_t kCdAmazons = 13;  // the Amazons add-on's CD
constexpr std::uint32_t kRandomRace = 0xff;
constexpr std::uint32_t kPromptRetry = 1;  // PromptForCD's third argument
constexpr std::uint32_t kCommandStartGame = 10;
constexpr std::int32_t kNetStateStartGame = 6;

// The CD to ask for.
std::uint32_t RequiredCd() {
    if ((g_gameSettings.get().IsMultiplayer() & 0xff) != 0) {
        return kCdMultiplayer;
    }
    bool amazons = false;
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(g_gameSettings.get().PlayerCount()); ++i) {
        if (g_gameSettings.get().PlayerSetup(i)->Race() == static_cast<std::uint32_t>(Race::Amazon)) {
            amazons = true;
        } else if (g_gameSettings.get().PlayerSetup(i)->Race() == kRandomRace &&
                   (g_config.get().HasAmazons() & 0xff) != 0) {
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
    const std::uint32_t canStart = CanStartGame();
    if ((canStart & 0xff) == 0) {
        return;
    }
    const std::uint32_t cd = RequiredCd();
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

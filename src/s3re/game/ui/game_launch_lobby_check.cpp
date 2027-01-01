#include "game/net/lobby_group_access.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/framework/critical_section.h"
#include "game/ui/inline_message_kit.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kLobbyLostText = 0x900a7;  // raw-ok: a text id, not an offset
constexpr std::uint32_t kNetPlayerLost = 6;
constexpr std::uint32_t kCommandLobbyLost = 13;

}  // namespace

S3RE_METHOD(0x00490f30, CGameLaunchDialog::CheckLobbyConnection);

// While the game launch screen waits for a lobby game, notices that the lobby server connection was lost: tells the
// player, leaves the lobby and the session, forgets the stored lobby login and ends the screen.
void CGameLaunchDialog::CheckLobbyConnection() {
    const GameLock locked(shared->GetLock());
    if (shared->online == 0) {
        return;
    }
    lobby::StatusMessage status{};
    do {  // 0x490f85
        if (!shared->lobby_manager->TakeStatusMessage(&status)) {
            return;
        }
    } while (status.GetKind() != kNetPlayerLost || status.GetValue() == 0);

    ui::message::ShowTextMessage(graphics, draw_thread, kLobbyLostText);
    shared->DisconnectFromLobby();
    shared->RequestLeaveSession();
    const std::string none(texts::kEmpty.c_str());
    g_config->SetLobbyLogin(0, &none, &none, 0);  // no name and password for the next logon
    Element()->PostCommand(kCommandLobbyLost, 0);
}

}  // namespace s3re::game

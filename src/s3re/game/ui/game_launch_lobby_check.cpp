// Menus::priv::CGameLaunchDialog::CheckLobbyConnection (0x00490f30;
// Dirk\netdialogs.cpp, wip/r19-part5). thiscall, no arguments, called by
// OnIdle; EAX unused by the caller (ours leaves 0).
//
//   setup = {0, 0, 0} (0x5dc810); CLock(shared->GetLock()) (0x4672d0,
//   0x60da00; EH state 0). Unless the shared data's lobby flag (+0x15c) is
//   clear, loops while the lobby (shared +0x164) hands out a player setup
//   (Lobby_sub_452510(&setup), false: done) until one has NetPlayer
//   (0x49fbb0) 6 and a non-zero member 4 (0x618250). Then: the lobby
//   connection is gone:
//   - message = string(string(string(TextAddress(0x900a7)))) (the inlined
//     null check, assign, copy constructor 0x4078a0 and assign 0x401d60),
//     CDrawThread::ShowMessageBox(+0xc0)(&message, 1) 0x496d50, then the
//     message's erase(0, npos) and _Tidy(true) (its inlined destructor);
//   - a second CLock on the same lock (state 6), DisconnectFromLobby
//     0x467890, RequestLeaveSession 0x4672e0;
//   - two strings built the same way from "" (0x7a7868),
//     GameConfig::SetLobbyLogin(0, &name, &password, 0) 0x412380 (probably
//     forgets the stored login), both destroyed;
//   - the element (vbptr +4) PostCommand(13, 0) 0x416140; ~CLock.
//   ~CLock.
// Unwinding (funcinfo 0x67a040, 17 states): reproduced as a table (state ->
// parent, action): the locks' ~CLock 0x60da20, the strings' _Tidy_free
// 0x401d20 or ~string 0x401b60, in the original's order.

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
#include "msvc6/string.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here.
// ui/lobby_manager_status.cpp
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
// Our replacement called here.

// Our replacements called here.
// framework/folded_getters.cpp
// framework/framework_helpers.cpp
::s3re::game::lobby::StatusMessage* LobbyClient_CStatusMessage_ConstructEmpty(::s3re::game::lobby::StatusMessage* self);
// framework/game_config_lobby.cpp
// framework/win32_locks.cpp
// graphics/graphics_helpers.cpp
// net/menu_shared_data.cpp
// net/net_player_setup.cpp
// ui/menu_thread_members.cpp
// ui/ui_group_children.cpp

namespace {

using msvc6::String;

constexpr std::uint32_t kLobbyLostText = 0x900a7;  // raw-ok: a text id, not an offset
constexpr std::uint32_t kNetPlayerLost = 6;
constexpr std::uint32_t kCommandLobbyLost = 13;


}  // namespace

S3RE_METHOD(0x00490f30, CGameLaunchDialog::CheckLobbyConnection);

// Purpose: While the game launch screen waits for a lobby game, notices
// that the lobby server connection was lost: tells the player, leaves the
// lobby and the session, forgets the stored lobby login and ends the
// screen.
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
    const String none(texts::kEmpty.c_str());
    g_config->SetLobbyLogin(0, &none, &none, 0);  // no name and password for the next logon
    Element()->PostCommand(kCommandLobbyLost, 0);
}

}  // namespace s3re::game

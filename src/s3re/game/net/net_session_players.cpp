// A player left the network session (Dirk\Net.cpp).

#include "game/debug_log.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kNoIndex = 0xffffffffu;

void Log(const GameText& format, std::uint32_t value) { DebugLog(format.c_str(), value); }

// The player's record; an exception is logged and goes on.
framework::CPlayer* GetPlayerGuarded(framework::CGameNetSession* self, std::uint32_t id) {
    try {
        return self->GetPlayer(id);
    } catch (...) {
        DebugLog(texts::kLobGetPlayerFromId5);
        throw;
    }
}

}  // namespace

S3RE_METHOD(0x00470980, net::NetSession::OnDestroyPlayer);

// Handles a player leaving the network session: notes it, updates the game settings' player slot and drops the player's
// sync entry.
void net::NetSession::OnDestroyPlayer(std::uint32_t id) {
    Log(texts::kNetOnDeletePlayer, id);
    const std::uint32_t index = g_gameSettings->NetIdOfPlayer(id);
    if (GetPlayerGuarded(this, id) == remote_player) {
        remote_player = nullptr;
        if (closed == 0) {
            became_host = 1;
        }
    }
    if (index != kNoIndex) {
        const std::uint32_t has = g_gameSettings->HasPlayerId(index);
        if ((has & 0xff) != 0) {
            g_gameSettings->DestroyPlayer(index, (has & 0xffffff00u) | closed);
        }
    }
    framework::CGameNetSession::OnDestroyPlayer(id);
    if (!sync_list.Remove(id)) {
        return;
    }
    Log(texts::kNetDeletingDelSyncEntry, id);
}

}  // namespace s3re::game

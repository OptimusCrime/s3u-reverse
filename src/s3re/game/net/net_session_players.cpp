// CNetSession::OnDeletePlayer (0x00470980, vtable slot 4; was CNetSession::
// vf04; Dirk\Net.cpp, netb-r17): thiscall (player) ret 4, called when a
// player leaves the session.
//
//   DebugLog "NET: OnDeletePlayer mit Id %x" (id); index = the game
//   settings' index of the id (GameSetup_sub_434ec0, -1: none); inside
//   try { } catch (...) { DebugLog "LOB: GetPlayerFromId.5"; throw; }:
//   CGameNetSession::GetPlayer(id) 0x5bd080. When that is the record at
//   +0xfc: +0xfc = 0 and, unless +0x100 (closed for joining) is set, +0x101
//   = 1. With an index: when GameSettings::HasPlayerId(index) 0x435590 says
//   so (AL), GameSetup_sub_434a00(index, x) where x is that call's EAX with
//   its low byte replaced by the byte +0x100 (the original loads the byte
//   into AL and pushes EAX). Then the base's CGameNetSession::vf04(player)
//   0x5bcad0; the sync dictionary (+0x928): its key slot (+0x78) = id,
//   base_find 0x60bab0; when found: key slot = id again, base_remove
//   0x60be20 and DebugLog "NET: Deleting Del-Sync entry for dpid %x". EAX:
//   base_find's 0, or the id (loaded into EAX for the
//   last DebugLog, a bare `ret` in this build).
//
// GetPlayer throws only on a network error.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kNoIndex = 0xffffffffu;

void Log(const GameText& format, std::uint32_t value) { DebugLog(format.c_str(), value); }

// The catch (...) around GetPlayer: log, then the exception goes on.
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

// Purpose: handles a player leaving the network session: notes it, updates
// the game settings' player slot and drops the player's sync entry.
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
    sync_list.last.key = id;
    if (sync_list.Plain()->BaseFind(&sync_list.last.key) == nullptr) {
        return;
    }
    sync_list.last.key = id;
    sync_list.Plain()->BaseRemove(&sync_list.last.key);
    Log(texts::kNetDeletingDelSyncEntry, id);
}

}  // namespace s3re::game

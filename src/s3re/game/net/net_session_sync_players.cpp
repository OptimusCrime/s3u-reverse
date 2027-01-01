// The session's list of players to synchronise (Dirk\Net.cpp).

#include "game/ui/game_settings_slot_info.h"
#include "containers/vector.h"
#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/clock.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uint32_t kSyncAdd = 1;
constexpr std::uint32_t kSyncDelete = 2;
constexpr std::size_t kRecordBytes = 24;

using IdVector = containers::SortedVector<std::uint32_t>;

using Member3 = std::uint32_t (*)(std::uint32_t, std::uint32_t a, std::uint32_t b, std::uint32_t c);

// Logs the old entries and clears the dictionary.
void ClearSyncList(net::NetSession* session) {
    for (const auto& [id, info] : session->sync_list) {
        DebugLog(texts::kNetClearingSyncEntry, id, info.flags);
    }
    session->sync_list.Clear();
}

}  // namespace

S3RE_METHOD(0x00471a60, net::NetSession::SyncPlayerList);

// Brings the session's sync list in line with the game settings' player list: players that joined get an "add" entry,
// players that left a "delete" entry, and each settings record learns its session player.
void net::NetSession::SyncPlayerList(const std::uint8_t* records) {
    IdVector gone;
    IdVector seen;
    ClearSyncList(this);
    for (const framework::SessionPlayerIndex& entry : playerIndex) {
        gone.Insert(entry.id);
    }
    std::uint32_t id = 0;  // the stale local (see the header)
    for (std::int32_t n = 0; n < static_cast<std::int32_t>(g_gameSettings->PlayerCount()); ++n) {
        const std::uint8_t* const entry = records + static_cast<std::uint32_t>(n) * kRecordBytes + 4;
        std::memcpy(&id, entry, sizeof(id));
        framework::CPlayer* player = nullptr;
        if (id != 0) {
            seen.Insert(id);
            std::int32_t at = 0;
            if (FindIndex(id, &at)) {
                if (const std::int32_t left = gone.IndexOf(id); left >= 0) {
                    gone.RemoveAt(left);
                }
                player = GetPlayer(id);
            } else if (!sync_list.Contains(id)) {
                DebugLog(texts::kNetAddingAddSync, id);
                sync_list.Insert(id, {kSyncAdd, Milliseconds()});
            }
        }
        SlotInfo record;
        std::memcpy(&record, entry, sizeof(record));
        GameSettings_ApplySlotInfo(&g_gameSettings.get(), record, player, player == local_player ? 1 : 0);
    }
    for (std::uint32_t i = 0; i < gone.size(); ++i) {
        if (sync_list.Contains(id)) {
            continue;
        }
        DebugLog(texts::kNetAddingDelSync, static_cast<std::uint32_t>(gone[i]));
        sync_list.Insert(gone[i], {kSyncDelete, Milliseconds()});
    }
}

}  // namespace s3re::game

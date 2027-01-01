// CNetSession::SyncPlayerList (0x00471a60; was Net_sub_471a60, its tail
// 0x471b8e was a false start: Net_sub_471b8e; Dirk\Net.cpp,
// wip/r18-part4). thiscall (records) ret 4; `records` is the game
// settings' player list (24-byte records, the network id at +4).
//
//   Two local WCValSortedVector<unsigned long> (0x472700(10, 5), vtable
//   0x657688): `gone` and `seen`. An iterator over the sync dictionary
//   (+0x928; 0x472780, vtable 0x657784): per entry DebugLog "NET:
//   Clearing Sync entry %x %u" (key, flags; 0 without a current node:
//   0x473110 gives the element), then the dictionary cleared (0x60bd80).
//   Every player record of the session's list (+0x10, 8 bytes each,
//   length +0x24; the index fix 0x4729a0) is put into `gone` (find, slot 3
//   with mode 3, then insertAt 0x428d10).
//   For each of the settings' records (count: 0x49f540 on the settings,
//   signed): with an id: put into `seen` the same way; the pair {id, 0}
//   (0x5bd200) looked up in the session's list (slot 3, mode 0; skipped
//   when it is empty). Known: the id is removed from `gone` (slot 3 mode
//   1, removeAt 0x60b1e0) and the player is GetPlayer(id) (0x5bd080, in a
//   try whose catch(...) only calls DebugLog, a bare `ret` in this build,
//   and rethrows). Unknown: the dictionary's search key (+0x928 + 0x78) =
//   id; when the key isn't there, DebugLog "NET: Adding Add-Sync entry for
//   dpid %x" and a CSyncInfo {id, 1, timeGetTime()} inserted (0x60bbe0).
//   Then the settings' 0x437080(the 24 bytes at record + 4 by value,
//   player (0 without one), player == the local player +0xf8).
//   For each id left in `gone` (operator[]'s check 0x428ee0): the search
//   key = the id of the LAST settings record (the original's stale local,
//   not the entry: probably a bug); when it isn't there, DebugLog "NET:
//   Adding Del-Sync entry for dpid %x" (the entry) and a CSyncInfo
//   {entry, 2, timeGetTime()} inserted.
//   Locals destroyed: the iterator's vtable 0x656a38, `seen` and `gone`
//   (vtable 0x65776c, 0x473060). EAX: the last destructor's.
//
// Known difference (uninitialized stack data, docs/reimplementation_notes.md):
// with no settings record (count <= 0) the stale search key of the last
// loop is an uninitialized local in the original; ours uses 0. The key
// only steers whether a Del-Sync entry is added; the game settings always
// hold at least the local player while a session runs, so the case does
// not occur. Known difference (as elsewhere in net/): when a callee
// throws, the original's frame destroys the locals; ours leaks their
// blocks (fatal paths only).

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

// Our replacements called here.
namespace s3re::game {
void GameSettings_ApplySlotInfo(GameSettings* self, SlotInfo info, s3re::game::framework::CPlayer* netPlayer,
                                std::uint32_t isLocal);  // game/ui/game_settings_slot_info.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uint32_t kSyncAdd = 1;
constexpr std::uint32_t kSyncDelete = 2;
constexpr std::size_t kRecordBytes = 24;

// (The tests' view of a dictionary entry.)

using IdVector = containers::SortedVector<std::uint32_t>;

using Member3 = std::uint32_t (*)(std::uint32_t, std::uint32_t a, std::uint32_t b, std::uint32_t c);

// 0x471a8d..0x471b39: the old entries logged, the dictionary cleared.
void ClearSyncList(net::NetSession* session) {
    for (const auto& [id, info] : session->sync_list) {
        DebugLog(texts::kNetClearingSyncEntry, id, info.flags);
    }
    session->sync_list.Clear();
}

}  // namespace

S3RE_METHOD(0x00471a60, net::NetSession::SyncPlayerList);

// Purpose: Brings the session's sync list in line with the game settings'
// player list: players that joined get an "add" entry, players that left
// a "delete" entry, and each settings record learns its session player.
void net::NetSession::SyncPlayerList(const std::uint8_t* records) {
    IdVector gone;
    IdVector seen;
    ClearSyncList(this);
    for (const framework::SessionPlayerIndex& entry : playerIndex) {
        gone.Insert(entry.id);
    }
    std::uint32_t id = 0;  // the stale local (see the header)
    // The count is read again before each record.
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

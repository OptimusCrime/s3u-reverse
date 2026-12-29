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

#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "system/clock.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/skip_list.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct SkipListIterBase;
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            const void* value);  // watcom/vector_insert.cpp
std::uint32_t __fastcall SkipListIter_Increment(SkipListIterBase* self, void*);  // watcom/list_iterators.cpp
std::uint32_t __fastcall Record8Vector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                std::uint32_t index);  // watcom/record8_vector.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __fastcall GameSettings_ApplySlotInfo(GameSettings* self, void*, SlotInfo info, s3re::game::framework::CPlayer* netPlayer,
                                                    std::uint32_t isLocal);  // game/ui/game_settings_slot_info.cpp
const s3re::game::net::SyncInfoNode* __fastcall Net_IsvListFirst0c(const s3re::watcom::SkipListIterBase* self, void*);        // game/net/net_small.cpp
::s3re::game::framework::SessionPlayerIndex* __fastcall DirectX_CPlayerIndex_ConstructFromId(::s3re::game::framework::SessionPlayerIndex* self, void*, std::uint32_t id,
        ::s3re::game::framework::CPlayer* player);  // game/framework/framework_helpers.cpp
std::uint32_t __fastcall Lobby_DwordVector_RemoveAt_60b1e0(s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t index);  // game/net/protocol_lists.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kIterIncrement = 0x00499df0;    // WCSkipListIterBase::operator++
constexpr std::uintptr_t kIterElement = 0x00473110;      // Net_IsvListFirst0c: the current element
constexpr std::uintptr_t kListClear = 0x0060bd80;        // WCSkipNonTempBase::clear
constexpr std::uintptr_t kListFind = 0x0060bab0;         // WCSkipNonTempBase::base_find(key*)
constexpr std::uintptr_t kListInsert = 0x0060bbe0;       // WCSkipNonTempBase::base_insert(info*)
constexpr std::uintptr_t kFixIndex = 0x004729a0;         // Record8Vector_FixIndex
constexpr std::uintptr_t kRemoveAt = 0x0060b1e0;         // removeAt(pos)
constexpr std::uintptr_t kSetPair = 0x005bd200;          // DirectX::CGameNetSession::CPlayerIndex::CPlayerIndex_id(a, b)
constexpr std::uintptr_t kGetPlayer = 0x005bd080;        // DirectX::CGameNetSession::GetPlayer(id)
constexpr std::uintptr_t kSettingsCount = 0x0049f540;    // the settings' dword +0x6c (record count)
constexpr std::uintptr_t kSettingsSetPlayer = 0x00437080;  // Net_sub_437080(record, player, local)

constexpr std::uint32_t kCapacity = 10;
constexpr std::uint32_t kGrow = 5;
constexpr std::uint32_t kFindSlot = 3;
constexpr std::uint32_t kModeAny = 0;
constexpr auto kModeExact = static_cast<watcom::FindMode>(1);
constexpr std::uint32_t kSyncAdd = 1;
constexpr std::uint32_t kSyncDelete = 2;
constexpr std::size_t kRecordBytes = 24;

// (The tests' view of a dictionary entry.)

using IdVector = watcom::WCValSortedVector<watcom::UnsignedLong>;

using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

std::uint32_t Find(VectorBase* vector, const void* value, std::uint32_t mode, std::uint32_t* pos) {
    return vector->Find(value, mode, pos);
}

// find (mode 3) on a non-empty vector, then insertAt.
void InsertSorted(IdVector* vector, watcom::UnsignedLong value) {
    std::int32_t pos = 0;
    if (vector->length != 0) {
        vector->Find(&value, watcom::FindMode::AfterLast, &pos);
    }
    watcom::IntVectorOf(vector->Plain())->InsertAt(static_cast<std::uint32_t>(pos), &value);
}

// The sync dictionary: true when `key` is there (the key goes through +0x9a0).
bool SyncHas(net::NetSession* session, std::uint32_t key) {
    net::SyncInfoDictionary* const list = session->sync_list.get();
    list->last.key = key;
    return list->Plain()->BaseFind(&list->last.key) != nullptr;
}

void AddSync(net::NetSession* session, std::uint32_t id, std::uint32_t flags, std::uint32_t time) {
    const net::SyncInfoDictionary::Pair info{id, {flags, time}};
    session->sync_list->Plain()->BaseInsert(&info);
}

// 0x471a8d..0x471b39: the old entries logged, the dictionary cleared.
void ClearSyncList(net::NetSession* session) {
    net::SyncInfoIterator iterator(*session->sync_list);
    while (++iterator != 0) {
        std::uint32_t flags = 0;
        if (iterator.current != 0) {
            flags = S3RE_CALL(kIterElement, Net_IsvListFirst0c)(iterator.Plain(), nullptr)->pair.value.flags;
        }
        std::uint32_t key = 0;
        if (iterator.current != 0) {
            key = S3RE_CALL(kIterElement, Net_IsvListFirst0c)(iterator.Plain(), nullptr)->pair.key;
        }
        GameDebugLog(texts::kNetClearingSyncEntry, key, flags);
    }
    session->sync_list->Clear();
}

}  // namespace

void __fastcall CNetSession_SyncPlayerList(net::NetSession* self, void* edx, const std::uint8_t* records);
using SyncPlayerListFn = decltype(&CNetSession_SyncPlayerList);

S3RE_HOOK(0x00471a60, CNetSession_SyncPlayerList, decltype(&CNetSession_SyncPlayerList), Original_CNetSession_SyncPlayerList,
          CNetSession_SyncPlayerList);

// Purpose: Brings the session's sync list in line with the game settings'
// player list: players that joined get an "add" entry, players that left
// a "delete" entry, and each settings record learns its session player.
void __fastcall CNetSession_SyncPlayerList(net::NetSession* self, void*, const std::uint8_t* records) {
    IdVector gone(kCapacity, kGrow);
    IdVector seen(kCapacity, kGrow);
    ClearSyncList(self);
    for (std::uint32_t i = 0; i < self->playerIndex.length; ++i) {
        const std::uint32_t at = S3RE_CALL(kFixIndex, watcom::Record8Vector_FixIndex)(
            &self->playerIndex, nullptr, i);
        InsertSorted(&gone, self->playerIndex[at].id);
    }
    std::uint32_t id = 0;  // the stale local (see the header)
    // The count is read again before each record.
    for (std::int32_t n = 0;
         n < static_cast<std::int32_t>(g_gameSettings->PlayerCount());
         ++n) {
        const std::uint8_t* const entry = records + static_cast<std::uint32_t>(n) * kRecordBytes + 4;
        std::memcpy(&id, entry, sizeof(id));
        framework::CPlayer* player = nullptr;
        if (id != 0) {
            InsertSorted(&seen, id);
            framework::SessionPlayerIndex pair;
            S3RE_CALL(kSetPair, DirectX_CPlayerIndex_ConstructFromId)(&pair, nullptr, id, nullptr);
            std::uint32_t pos = 0;
            const bool known = self->playerIndex.length != 0 && Find(&self->playerIndex, &pair, kModeAny, &pos) != 0;
            if (known) {
                std::int32_t goneAt = 0;
                const watcom::UnsignedLong left = id;
                IdVector* const ids = &gone;
                if (ids->length != 0 && ids->Find(&left, kModeExact, &goneAt) != 0) {
                    S3RE_CALL(kRemoveAt, Lobby_DwordVector_RemoveAt_60b1e0)(gone.Plain(), nullptr,
                                                                            static_cast<std::uint32_t>(goneAt));
                }
                player = self->GetPlayer(id);
            } else if (!SyncHas(self, id)) {
                GameDebugLog(texts::kNetAddingAddSync, id);
                AddSync(self, id, kSyncAdd, Milliseconds());
            }
        }
        SlotInfo record;
        std::memcpy(&record, entry, sizeof(record));
        S3RE_CALL(kSettingsSetPlayer, GameSettings_ApplySlotInfo)(
            &g_gameSettings.get(), nullptr, record, player, player == self->local_player ? 1 : 0);
    }
    for (std::uint32_t i = 0; i < gone.length; ++i) {
        if (SyncHas(self, id)) {
            continue;
        }
        GameDebugLog(texts::kNetAddingDelSync, static_cast<std::uint32_t>(gone[gone.Plain()->Index(i)]));
        const std::uint32_t time = Milliseconds();
        AddSync(self, gone[gone.Plain()->Index(i)], kSyncDelete, time);
    }
}

}  // namespace s3re::game

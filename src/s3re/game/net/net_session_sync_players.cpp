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
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
struct SkipListIterBase;
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            std::uint32_t value);  // watcom/vector_insert.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseFind(void* self, void*,
                                                    std::uint32_t key);  // watcom/skiplist_ops.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void*,
                                                      std::uint32_t key);  // watcom/skiplist_ops.cpp
SkipListIterBase* __fastcall SkipListIterConstructor_472780(
    SkipListIterBase* self, void*, std::uint32_t dictionary);                    // watcom/list_iterators.cpp
std::uint32_t __fastcall SkipListIter_Increment(SkipListIterBase* self, void*);  // watcom/list_iterators.cpp
std::uint32_t __fastcall WCSkipNonTempBase_Clear(void* self, void*);             // watcom/skiplist_ops.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_472700(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall Record8Vector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                std::uint32_t index);  // watcom/record8_vector.cpp
std::uint32_t __fastcall VectorDestructor_473060(::s3re::watcom::VectorBase* self,
                                                 void*);  // watcom/bare_vectors.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __fastcall GameSettings_ApplySlotInfo(GameSettings* self, void*, SlotInfo info, std::uint32_t netPlayer,
                                                    std::uint32_t isLocal);  // game/ui/game_settings_slot_info.cpp
std::uint32_t __fastcall Net_IsvListFirst0c(std::uintptr_t self, void*);        // game/net/net_small.cpp
std::uint32_t __fastcall DirkPlayer_RequestedRace(std::uintptr_t self, void*);  // game/net/net_player_setup.cpp
std::uint32_t __fastcall NetSession_SetPair_5bd200(void* self, void*, std::uint32_t a,
                                                   std::uint32_t b);  // game/framework/framework_helpers.cpp
std::uint32_t __fastcall Lobby_DwordVector_RemoveAt_60b1e0(void* self, void*,
                                                           std::uint32_t index);  // game/net/protocol_lists.cpp
std::uint32_t __fastcall DirectX_CGameNetSession_GetPlayer(
    void* self, void*, std::uint32_t id);  // game/framework/directx_netsession_game.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uintptr_t kSortedConstruct = 0x00472700;  // WCSortedVectorBase<unsigned long>(capacity, grow)
constexpr std::uintptr_t kSortedDestroy = 0x00473060;    // ~WCBareVectorBase<unsigned long>
constexpr std::uintptr_t kIterConstruct = 0x00472780;    // the sync dictionary's iterator(list)
constexpr std::uintptr_t kIterIncrement = 0x00499df0;    // WCSkipListIterBase::operator++
constexpr std::uintptr_t kIterElement = 0x00473110;      // Net_IsvListFirst0c: the current element
constexpr std::uintptr_t kListClear = 0x0060bd80;        // WCSkipNonTempBase::clear
constexpr std::uintptr_t kListFind = 0x0060bab0;         // WCSkipNonTempBase::base_find(key*)
constexpr std::uintptr_t kListInsert = 0x0060bbe0;       // WCSkipNonTempBase::base_insert(info*)
constexpr std::uintptr_t kFixIndex = 0x004729a0;         // Record8Vector_FixIndex
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;       // operator[]'s index check
constexpr std::uintptr_t kInsertAt = 0x00428d10;         // insertAt(pos, value*)
constexpr std::uintptr_t kRemoveAt = 0x0060b1e0;         // removeAt(pos)
constexpr std::uintptr_t kSetPair = 0x005bd200;          // NetSession::SetPair_5bd200(a, b)
constexpr std::uintptr_t kGetPlayer = 0x005bd080;        // DirectX::CGameNetSession::GetPlayer(id)
constexpr std::uintptr_t kSettingsCount = 0x0049f540;    // the settings' dword +0x6c (record count)
constexpr std::uintptr_t kSettingsSetPlayer = 0x00437080;  // Net_sub_437080(record, player, local)

const std::uint32_t kSortedVtable = vtables::kWCValSortedVector_ulong;
const std::uint32_t kSortedDestroyVtable = vtables::kWCSortedVectorBase_ulong;  // its destructor's
const std::uint32_t kIterVtable = vtables::kWCValSkipListDictIter_ulong_CSyncInfo;
const std::uint32_t kIterBaseVtable = vtables::kWCIterExcept;
constexpr std::uint32_t kCapacity = 10;
constexpr std::uint32_t kGrow = 5;
constexpr std::uint32_t kFindSlot = 3;
constexpr std::uint32_t kModeInsert = 3;
constexpr std::uint32_t kModeAny = 0;
constexpr std::uint32_t kModeExact = 1;
constexpr std::uint32_t kSyncAdd = 1;
constexpr std::uint32_t kSyncDelete = 2;
constexpr std::size_t kRecordBytes = 24;

#pragma pack(push, 1)
struct SessionView {
    std::uint8_t unk000[0x10];
    VectorBase players;          // +0x10 8-byte player records (id first)
    std::uint8_t unk02c[0xf8 - 0x2c];
    std::uint32_t local_player;  // +0xf8
    std::uint8_t unk0fc[0x928 - 0xfc];
    std::uint8_t sync_list[0x78];  // +0x928 WCValSkipListDict<unsigned long, CSyncInfo>
    std::uint32_t sync_key;        // +0x9a0 its search key
};
struct SyncInfo {
    std::uint32_t id;
    std::uint32_t flags;
    std::uint32_t time;
};
struct SettingsRecord {  // the 24 bytes passed by value
    std::uint32_t words[6];
};
#pragma pack(pop)
static_assert(offsetof(SessionView, players) == 0x10);
static_assert(offsetof(SessionView, local_player) == 0xf8);
static_assert(offsetof(SessionView, sync_list) == 0x928);
static_assert(offsetof(SessionView, sync_key) == 0x9a0);

using Member0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using SetPlayerFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, SettingsRecord record,
                                               std::uint32_t player, std::uint32_t local);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Find(std::uint32_t object, std::uint32_t value, std::uint32_t mode, std::uint32_t* pos) {
    const std::uint32_t vtable = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(object));
    const std::uint32_t fn = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(vtable))[kFindSlot];
    return reinterpret_cast<Member3>(fn)(object, nullptr, value, mode, Word(pos));
}
std::uint32_t Settings() { return static_cast<std::uint32_t>(g_gameSettings.address()); }

// find (mode 3) on a non-empty vector, then insertAt.
void InsertSorted(VectorBase* vector, std::uint32_t value) {
    std::uint32_t pos = 0;
    if (vector->length != 0) {
        Find(Word(vector), value, kModeInsert, &pos);
    }
    S3RE_CALL(kInsertAt, watcom::WordVectorInsertAt)(reinterpret_cast<watcom::VectorBase*>(vector), nullptr, pos,
                                                     value);
}

// The sync dictionary: true when `key` is there (the key goes through +0x9a0).
bool SyncHas(SessionView* session, std::uint32_t key) {
    session->sync_key = key;
    return S3RE_CALL(kListFind, watcom::WCSkipNonTempBase_BaseFind)(session->sync_list, nullptr,
                                                                    Word(&session->sync_key)) != 0;
}

void AddSync(SessionView* session, std::uint32_t id, std::uint32_t flags, std::uint32_t time) {
    SyncInfo info{id, flags, time};
    S3RE_CALL(kListInsert, watcom::WCSkipNonTempBase_BaseInsert)(session->sync_list, nullptr, Word(&info));
}

// 0x471a8d..0x471b39: the old entries logged, the dictionary cleared.
void ClearSyncList(SessionView* session) {
    std::uint32_t iterator[5] = {};
    S3RE_CALL(kIterConstruct, watcom::SkipListIterConstructor_472780)(
        reinterpret_cast<watcom::SkipListIterBase*>(iterator), nullptr, Word(session->sync_list));
    iterator[0] = kIterVtable;
    while (S3RE_CALL(kIterIncrement, watcom::SkipListIter_Increment)(
               reinterpret_cast<watcom::SkipListIterBase*>(iterator), nullptr) != 0) {
        std::uint32_t flags = 0;
        if (iterator[3] != 0) {
            flags = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(
                S3RE_CALL(kIterElement, Net_IsvListFirst0c)(Word(iterator), nullptr)))[1];
        }
        std::uint32_t key = 0;
        if (iterator[3] != 0) {
            key = *reinterpret_cast<const std::uint32_t*>(
                static_cast<std::uintptr_t>(S3RE_CALL(kIterElement, Net_IsvListFirst0c)(Word(iterator), nullptr)));
        }
        GameDebugLog(texts::kNetClearingSyncEntry, key, flags);
    }
    S3RE_CALL(kListClear, watcom::WCSkipNonTempBase_Clear)(session->sync_list, nullptr);
    iterator[0] = kIterBaseVtable;  // (stored at the end in the original; the local is not read again)
}

}  // namespace

std::uint32_t __fastcall CNetSession_SyncPlayerList(std::uintptr_t self, void* edx, std::uint32_t records);
using SyncPlayerListFn = decltype(&CNetSession_SyncPlayerList);

S3RE_HOOK(0x00471a60, CNetSession_SyncPlayerList, SyncPlayerListFn, Original_CNetSession_SyncPlayerList,
          CNetSession_SyncPlayerList);

// Purpose: Brings the session's sync list in line with the game settings'
// player list: players that joined get an "add" entry, players that left
// a "delete" entry, and each settings record learns its session player.
std::uint32_t __fastcall CNetSession_SyncPlayerList(std::uintptr_t self, void*, std::uint32_t records) {
    auto* const session = reinterpret_cast<SessionView*>(self);
    VectorBase gone, seen;
    S3RE_CALL(kSortedConstruct, watcom::VectorConstructor_472700)(reinterpret_cast<watcom::VectorBase*>(&gone),
                                                                  nullptr, kCapacity, kGrow);
    gone.vtable = kSortedVtable;
    S3RE_CALL(kSortedConstruct, watcom::VectorConstructor_472700)(reinterpret_cast<watcom::VectorBase*>(&seen),
                                                                  nullptr, kCapacity, kGrow);
    seen.vtable = kSortedVtable;
    ClearSyncList(session);
    for (std::uint32_t i = 0; i < session->players.length; ++i) {
        const std::uint32_t at = S3RE_CALL(kFixIndex, watcom::Record8Vector_FixIndex)(
            reinterpret_cast<watcom::VectorBase*>(&session->players), nullptr, i);
        InsertSorted(&gone, session->players.data + at * 8);
    }
    std::uint32_t id = 0;  // the stale local (see the header)
    // The count is read again before each record.
    for (std::int32_t n = 0;
         n < static_cast<std::int32_t>(S3RE_CALL(kSettingsCount, DirkPlayer_RequestedRace)(Settings(), nullptr));
         ++n) {
        const std::uint32_t entry = records + static_cast<std::uint32_t>(n) * kRecordBytes + 4;
        id = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(entry));
        std::uint32_t player = 0;
        if (id != 0) {
            InsertSorted(&seen, Word(&id));
            std::uint32_t pair[2];
            S3RE_CALL(kSetPair, NetSession_SetPair_5bd200)(pair, nullptr, id, 0);
            std::uint32_t pos = 0;
            const bool known = session->players.length != 0 && Find(Word(&session->players), Word(pair), kModeAny, &pos) != 0;
            if (known) {
                pos = 0;
                if (gone.length != 0 && Find(Word(&gone), Word(&id), kModeExact, &pos) != 0) {
                    S3RE_CALL(kRemoveAt, Lobby_DwordVector_RemoveAt_60b1e0)(&gone, nullptr, pos);
                }
                player = S3RE_CALL(kGetPlayer, DirectX_CGameNetSession_GetPlayer)(session, nullptr, id);
            } else if (!SyncHas(session, id)) {
                GameDebugLog(texts::kNetAddingAddSync, id);
                AddSync(session, id, kSyncAdd, g_importTimeGetTime.get()());
            }
        }
        SettingsRecord record;
        std::memcpy(&record, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(entry)), sizeof(record));
        S3RE_CALL_AS(kSettingsSetPlayer, GameSettings_ApplySlotInfo, SetPlayerFn)(
            Settings(), nullptr, record, player, player == session->local_player ? 1 : 0);
    }
    for (std::uint32_t i = 0; i < gone.length; ++i) {
        if (SyncHas(session, id)) {
            continue;
        }
        const auto* data = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(gone.data));
        GameDebugLog(texts::kNetAddingDelSync,
                     data[static_cast<std::uint32_t>(S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
                         reinterpret_cast<watcom::PtrVector*>(&gone), nullptr, i))]);
        const std::uint32_t time = g_importTimeGetTime.get()();
        const std::uint32_t at = S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
            reinterpret_cast<watcom::PtrVector*>(&gone), nullptr, i);
        data = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(gone.data));
        AddSync(session, data[at], kSyncDelete, time);
    }
    seen.vtable = kSortedDestroyVtable;
    S3RE_CALL(kSortedDestroy, watcom::VectorDestructor_473060)(reinterpret_cast<watcom::VectorBase*>(&seen),
                                                               nullptr);
    gone.vtable = kSortedDestroyVtable;
    return S3RE_CALL(kSortedDestroy, watcom::VectorDestructor_473060)(reinterpret_cast<watcom::VectorBase*>(&gone),
                                                                      nullptr);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the session at kThis in a random
// buffer. Real: the sorted vectors (constructor, find, insertAt, removeAt,
// destructor; their blocks from a per-run operator new stub over the
// buffer), the index checks and SetPair. Recording stubs: the iterator
// (a fake walk of 0..4 entries in the buffer), the dictionary's clear,
// find (result per call from the case) and insert (the CSyncInfo's
// contents), GetPlayer, the settings' count and set-player (the record by
// contents, the flag's low byte: the original pushes EDX after `sete dl`),
// DebugLog; timeGetTime a fake clock.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uintptr_t kDebugLog = 0x00428720;
constexpr std::size_t kRecords = 0x0100;   // the settings' records (up to 6)
constexpr std::size_t kPlayers = 0x0200;   // the session's 8-byte records (up to 8)
constexpr std::size_t kElements = 0x0280;  // the iterator's elements
constexpr std::size_t kBlocks = 0x2000;    // operator new's blocks (0x100 bytes each)
constexpr std::size_t kLocalPlayerObject = 0x3000;
constexpr std::size_t kSessionVtable = 0x3100;  // the session list's vtable (slot 3: SessionFindStub)

struct Plan {
    std::uint32_t walk;       // iterator steps
    std::uint32_t count;      // settings records
    std::uint32_t findBits;   // dictionary find results, one bit per call
    std::uint32_t playerBits;  // GetPlayer: the local player or another
};
Plan g_plan;
std::uint32_t g_steps, g_finds, g_gets, g_blocks, g_time;

std::uint32_t __stdcall FakeTimeGetTime() { return g_time += 17; }

class FakeClock {
public:
    FakeClock() {
        const void* fake = reinterpret_cast<const void*>(&FakeTimeGetTime);
        test::PatchBytes(Entry(), &fake, sizeof(fake));
    }
    ~FakeClock() { test::UnpatchBytes(Entry()); }
    FakeClock(const FakeClock&) = delete;
    FakeClock& operator=(const FakeClock&) = delete;

private:
    static std::uintptr_t Entry() { return reinterpret_cast<std::uintptr_t>(&g_importTimeGetTime); }
};

std::uint32_t Base(std::size_t offset) { return static_cast<std::uint32_t>(kit::Current().base + offset); }

std::uint32_t __fastcall IterConstructStub(std::uint32_t self, void*, std::uint32_t list) {
    auto* const iterator = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(self));
    for (int k = 0; k < 5; ++k) {
        iterator[k] = 0x11110000u + k;
    }
    const std::uint32_t args[1] = {list};
    return kit::Record(kIterConstruct, self, args, 1, false);
}
std::uint32_t __fastcall IterIncrementStub(std::uint32_t self, void*) {
    auto* const iterator = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(self));
    const std::uint32_t step = g_steps++;
    // A null current node now and then (the logged values are 0 then).
    iterator[3] = step < g_plan.walk && step % 3 != 2 ? Base(kElements + 8 * step) : 0;
    const std::uint32_t args[1] = {iterator[0]};
    kit::Record(kIterIncrement, self, args, 1, false);
    return step < g_plan.walk ? 1 : 0;
}
std::uint32_t __fastcall IterElementStub(std::uint32_t self, void*) {
    const auto* const iterator = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(self));
    const std::uint32_t args[1] = {iterator[3]};
    kit::Record(kIterElement, self, args, 1);
    return iterator[3];
}
std::uint32_t __fastcall InsertStub(std::uint32_t self, void*, std::uint32_t info) {
    const auto* const sync = reinterpret_cast<const SyncInfo*>(static_cast<std::uintptr_t>(info));
    const std::uint32_t args[3] = {sync->id, sync->flags, sync->time};
    return kit::Record(kListInsert, self, args, 3, false);
}
std::uint32_t __fastcall SetPlayerStub(std::uint32_t self, void*, SettingsRecord record, std::uint32_t player,
                                       std::uint32_t local) {
    const std::uint32_t args[8] = {record.words[0], record.words[1], record.words[2], record.words[3],
                                   record.words[4], record.words[5], player, local & 0xff};
    return kit::Record(kSettingsSetPlayer, self, args, 8, false);
}

// The session list's find (slot 3): the pair's 8 bytes (the kit would
// record 16 bytes behind a stack pointer, 8 of them other locals).
constexpr std::uint32_t kSessionFindId = 0xf3000000u;
std::uint32_t __fastcall SessionFindStub(std::uint32_t self, void*, std::uint32_t pair, std::uint32_t mode,
                                         std::uint32_t pos) {
    const auto* const words = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(pair));
    const std::uint32_t args[4] = {words[0], words[1], mode, pos};
    kit::Record(kSessionFindId, self, args, 4, false);
    return (words[0] ^ g_plan.findBits) & 1;
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    switch (call.callee) {
    case msvc6::kOperatorNew:
        return Base(kBlocks + 0x100 * (g_blocks++ % 16));
    case kSettingsCount:
        return g_plan.count;
    case kListFind:
        return (g_plan.findBits >> (g_finds++ % 32)) & 1;
    case kGetPlayer:
        return (g_plan.playerBits >> (g_gets++ % 32)) & 1 ? Base(kLocalPlayerObject) : 0x4000 + g_gets;
    default:
        return call.callee ^ call.self;
    }
}

void Setup(test::Rng& r, std::uint8_t* b) {
    g_plan.walk = r.Below(5);
    g_plan.count = r.Range(1, 6);
    g_plan.findBits = r.Next32() & r.Next32();
    g_plan.playerBits = r.Next32();
    auto* const session = reinterpret_cast<SessionView*>(b + kThis);
    // Ids from a small pool, so the lists overlap.
    for (std::uint32_t n = 0; n < 6; ++n) {
        kit::Put(b, kRecords + kRecordBytes * n + 4, r.Chance(1, 5) ? 0 : 1 + r.Below(9));
    }
    const std::uint32_t players = r.Chance(1, 5) ? 0 : r.Below(9);
    for (std::uint32_t k = 0; k < players; ++k) {
        kit::Put(b, kPlayers + 8 * k, 1 + r.Below(9));
    }
    kit::Link(b, kThis + 0x10, kSessionVtable);
    kit::Put(b, kSessionVtable + 4 * kFindSlot, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&SessionFindStub)));
    session->players.data = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(b) + kPlayers);
    session->players.length = players;
    session->local_player = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(b) + kLocalPlayerObject);
}

void Reset() {
    g_steps = g_finds = g_gets = g_blocks = 0;
    g_time = 1000;
}

void CompareAll(test::Context& ctx, SyncPlayerListFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kListClear, 0>()
        .This<kListFind, 1>()
        .This<kGetPlayer, 1>()
        .This<kSettingsCount, 0>()
        .Cdecl<kDebugLog, 3>()
        .Cdecl<msvc6::kOperatorNew, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    test::ScopedJump iterConstruct(kIterConstruct, reinterpret_cast<const void*>(&IterConstructStub));
    test::ScopedJump iterIncrement(kIterIncrement, reinterpret_cast<const void*>(&IterIncrementStub));
    test::ScopedJump iterElement(kIterElement, reinterpret_cast<const void*>(&IterElementStub));
    test::ScopedJump insert(kListInsert, reinterpret_cast<const void*>(&InsertStub));
    test::ScopedJump setPlayer(kSettingsSetPlayer, reinterpret_cast<const void*>(&SetPlayerStub));
    const FakeClock clock;
    kit::Compare(
        ctx, "CNetSession::SyncPlayerList", cases, Setup,
        [](std::uintptr_t base, test::Rng&) {
            Reset();
            return Original_CNetSession_SyncPlayerList(base + kThis, nullptr, Base(kRecords));
        },
        [&](std::uintptr_t base, test::Rng&) {
            Reset();
            return ours(base + kThis, nullptr, Base(kRecords));
        },
        0xffffffffu, Effect);
}

// Wrong: the search key changed.
std::uint32_t __fastcall WrongSync(std::uintptr_t self, void* edx, std::uint32_t records) {
    const std::uint32_t result = CNetSession_SyncPlayerList(self, edx, records);
    reinterpret_cast<SessionView*>(self)->sync_key ^= 0x80;
    return result;
}

}  // namespace

S3RE_TEST(NetSessionSyncPlayers_MatchOriginal) {
    CompareAll(ctx, &CNetSession_SyncPlayerList, 400);
}

S3RE_TEST(NetSessionSyncPlayers_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, &WrongSync, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS


}  // namespace s3re::game

// Small tables, rings and timers in the world object (all names provisional:
// what the entries mean is not known yet).
//
// CGameData::AllocBuildingExtra (0x004df0a0): (value) takes the first free
//   record 1..998 of the 0x5a-byte records at world+0x10f45e8 (free: byte
//   +0x0 == 0xff), raises the high-water mark (uint32 world+0x110a578) and
//   initializes it: +0x0 = value (low byte), +0x1 = 1, uint16 +0x2..+0x10 =
//   0xffff, bytes +0x12..+0x59 = 0. Returns its number, 0 if none is free
//   (record 999 is never used). Only 0x4dbc50 calls it and stores the
//   number at building +0x34. ret 4.
// CGameData::AddTimer (0x004fefd0): (ten uint16 values) takes
//   the first free record 1..9998 of the 20-byte records at world+0x36700
//   (free: uint16 +0x0 == 0), raises the high-water mark (uint32 at
//   world+0x67440, right before the tile records) and stores the ten values.
//   EAX = world + 20 * record, or world + 0x36700 + 20 * 9999 when full.
//   ret 0x28.
// CGameData::QueueEvent (0x004e8ad0): (type, a, b, c) appends {type, a, b,
//   c} (int32 each) to the 1000-entry ring at world+0x32878 (write index
//   world+0x366fc). For type 6 it first scans the 12-byte ring at
//   world+0x2f990 (read/write indices world+0x32870/+0x32874) and appends
//   nothing if it holds an entry {6, a, ..}. EAX = the new write index
//   before wrapping (1..1000), or, when skipped, the index after the
//   duplicate (wrapped; one caller passes EAX on). ret 0x10.
// CGameData::QueuePendingEvent (0x004e8ba0): (type, a, b) appends {type,
//   a, b} (int32 each) to the 12-byte ring at world+0x2f990 (the ring that
//   QueueEvent checks; read/write indices world+0x32870/+0x32874; no
//   full check). For type 4 it first scans the ring from read to write and
//   appends nothing if it holds an entry {4, a, ..}. EAX as in QueueEvent:
//   the new write index before wrapping (1..1000), or, when skipped, the
//   index after the duplicate (wrapped). ret 0xc; callers ignore EAX.
// CGameData::QueueMarkedTile (0x004e6c40): (x, y, player) if the tile has
//   flag 0x10 and not flag 0x1 in byte +0xa and is owned by `player` (byte
//   +0x8, compared as int32): clears flag 0x10 and appends (x, y) as uint16
//   pairs to the 10000-entry ring at world+0xdfdc48 (index world+0xe0788c).
//   ret 0xc; callers ignore EAX.
// CGameData::QueueMarkedTileTerrain5To7 (0x0051ce50): (x, y) the same
//   without the owner check, but only if byte +0x6 (the terrain byte at
//   world+0x6744a) is 5, 6 or 7 and flag 0x80 of byte +0xa is clear (flag
//   0x1 is not tested). ret 8; EAX ignored (callers: 0x51cee0).
// CGameData::QueueMarkedTileNoOwner (0x0051d3d0): (x, y) like
//   QueueMarkedTile without the owner check. ret 8; EAX ignored (callers:
//   0x51d450).
// CGameData::CountDownTimers (0x004fee00): 42 lists of 10 entries of 12
//   bytes at world+0x2e5e0; an entry is active while its int32 +0x0 is not
//   0, and the active entries come first. Decrements every active entry;
//   an entry that reaches 0 is removed (the entries after it move up, the
//   last one is cleared). Called once per UpdateEconomy. Plain ret; EAX
//   ignored.
// CGameData::AddPileClaim (0x00510770; was AddToRecentPositions): (settler,
//   pile) the 128 pile claims {pile, settler} at world+0x1195dd4
//   (layout::PileClaim). If the claim is not in the list, stores it in
//   the first empty slot (both words 0) searching downwards from the slot
//   before the cursor g_pileClaimsCursor (0x7ace60, wrapping from 0 to
//   127; loops forever if no slot is empty). Only caller: UpdateSettlers
//   job 0x152; CountOtherPileClaims 0x510800 reads the list. The logic thread clears the
//   cursor's slot and advances it every step (0x53de6f). ret 8; EAX ignored.
// CGameData::ReplaceTileWord16AndQueue (0x0051c560): (x, y, expected,
//   value) if the uint16 at tile +0x16 (zero-extended) equals `expected`
//   (int32): sets it to `value` (low word) and appends (x, y) to the tile
//   ring (no flag change, no ring-full check). One step of the flood fill
//   0x51c6c0, which uses the tile ring as its queue. ret 0x10; EAX ignored.
// CGameData::ReplaceTileByte10AndQueue (0x0051c820): the same for the byte
//   at tile +0x10 (`value` low byte). Step of the flood fill 0x51c8a0.
//   ret 0x10; EAX ignored.
// All thiscall (ECX = world).


#include "game/globals.h"
#include "game/world.h"
#include "hooks.h"
#include "test/difftest.h"
#include "test/world_buffer.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

using layout::Timer;
using layout::Event;
using layout::NotificationTimer;
using layout::PendingEvent;
using layout::Tile;
using layout::Trade;

namespace {

constexpr std::uint32_t kBuildingExtraLimit = layout::kMaxTrade + 1;  // 999: never used
constexpr std::uint32_t kTimerLimit = layout::kMaxTimer + 1;    // 9999: never used

constexpr std::uint32_t kRingEntries = 1000;
constexpr std::uint32_t kDedupedType = 6;
constexpr std::uint32_t kDedupedPendingType = 4;

constexpr std::uint32_t kTileRingEntries = 10000;

constexpr std::uint32_t kTimerLists = 42;
constexpr std::uint32_t kTimersPerList = 10;

constexpr std::uint32_t kPileClaimCount = 0x80;

std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::uint16_t PileClaimsCursor() {
    return g_pileClaimsCursor;
}

// The tile (x, y) for 32-bit coordinates: the offset is computed in 32 bits,
// as in the original (no range check).
Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

}  // namespace

using ValueFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t value);
using Alloc36700Fn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t a0,
                                                std::uint32_t a1, std::uint32_t a2,
                                                std::uint32_t a3, std::uint32_t a4,
                                                std::uint32_t a5, std::uint32_t a6,
                                                std::uint32_t a7, std::uint32_t a8,
                                                std::uint32_t a9);
using QueueEventFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t type,
                                                std::uint32_t a, std::uint32_t b, std::uint32_t c);
using QueuePendingEventFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t type,
                                                       std::uint32_t a, std::uint32_t b);
using QueueTileFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x,
                                               std::uint32_t y, std::uint32_t player);
using NoArgFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx);
using PositionFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x,
                                              std::uint32_t y);
using ReplaceTileFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x,
                                                 std::uint32_t y, std::uint32_t expected,
                                                 std::uint32_t value);

// Purpose: Finds a free record in a table of extra data that some buildings need (probably for production
// or storage details) and initialises it.
std::uint32_t __fastcall CGameData_AllocBuildingExtra(CGameData* world, void*,
                                                      std::uint32_t value) {
    std::uint32_t record = 1;
    while (world->trades[record].kind != 0xff) {
        if (record == kBuildingExtraLimit) {
            return 0;
        }
        ++record;
    }
    if (record == kBuildingExtraLimit) {
        return 0;
    }
    if (record > world->trade_high_water) {
        world->trade_high_water = record;
    }
    Trade& trade = world->trades[record];
    trade.kind = static_cast<std::uint8_t>(value);
    trade.mode = 1;
    // The words +0x2..+0x10 in address order: route_x[0..3], route_y[0..3].
    for (std::uint16_t& word : trade.route_x) {
        word = 0xffff;
    }
    for (std::uint16_t& word : trade.route_y) {
        word = 0xffff;
    }
    // Bytes +0x12..+0x59 (ordered and coming) in one go, as the original.
    std::memset(trade.ordered, 0, sizeof(Trade) - offsetof(Trade, ordered));
    return record;
}

// Purpose: Finds a free record in a table of small 20-byte records (purpose unknown) and stores ten values
// in it.
void __fastcall CGameData_AddTimer(CGameData* world, void*, std::uint32_t a0,
                                                         std::uint32_t a1, std::uint32_t a2,
                                                         std::uint32_t a3, std::uint32_t a4,
                                                         std::uint32_t a5, std::uint32_t a6,
                                                         std::uint32_t a7, std::uint32_t a8,
                                                         std::uint32_t a9) {
    std::uint32_t record = 1;
    while (world->timers[record].type != 0 && record != kTimerLimit) {
        ++record;
    }
    if (record == kTimerLimit) {
        return;
    }
    if (record > world->timer_high_water) {
        world->timer_high_water = record;
    }
    Timer& effect = world->timers[record];
    effect.type = static_cast<std::uint16_t>(a0);
    effect.countdown = static_cast<std::uint16_t>(a1);
    const std::uint32_t params[] = {a2, a3, a4, a5, a6, a7, a8, a9};
    for (std::uint32_t i = 0; i < 8; ++i) {
        effect.params[i] = static_cast<std::uint16_t>(params[i]);
    }
    // world + 20 * record (not the record's address: the original's index arithmetic).
}

// Purpose: Adds an event to the world's event queue (e.g. 'settler changed', 'building finished'), from
// which other parts of the game (probably the UI, sound and messages) learn what happened. Some
// duplicate events are skipped.
void __fastcall CGameData_QueueEvent(CGameData* world, void*, std::uint32_t type,
                                              std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    if (type == kDedupedType) {
        std::uint32_t read = world->pending_event_index.read;
        const std::uint32_t write = world->pending_event_index.write;
        if (read != write) {
            bool found = false;
            do {
                const PendingEvent& entry = world->pending_events[read];
                found = static_cast<std::uint32_t>(entry.type) == kDedupedType &&
                        static_cast<std::uint32_t>(entry.a) == a;
                if (++read == kRingEntries) {
                    read = 0;
                }
            } while (!found && read != write);
            if (found) {
                return;  // the index after the duplicate
            }
        }
    }
    // The write index is read again for every field, as in the original.
    world->events[world->event_index.write].type = static_cast<std::int32_t>(type);
    world->events[world->event_index.write].a = static_cast<std::int32_t>(a);
    world->events[world->event_index.write].b = static_cast<std::int32_t>(b);
    world->events[world->event_index.write].c = static_cast<std::int32_t>(c);
    const std::uint32_t next = world->event_index.write + 1;
    world->event_index.write = next == kRingEntries ? 0 : next;
}

namespace {

// Appends (x, y) to the tile ring and clears flag 0x10 of the tile.
void PushMarkedTile(CGameData* world, Tile& tile, std::uint32_t x, std::uint32_t y) {
    world->tile_ring[world->tile_ring_index.write].x = static_cast<std::uint16_t>(x);
    world->tile_ring[world->tile_ring_index.write].y = static_cast<std::uint16_t>(y);
    tile.flags &= 0xef;
    const std::uint32_t next = world->tile_ring_index.write + 1;
    world->tile_ring_index.write = next == kTileRingEntries ? 0 : next;
}

}  // namespace

// Purpose: One step of a flood fill over a player's marked tiles: queues a neighbour if it is marked and
// belongs to that player, and unmarks it so it is visited only once.
void __fastcall CGameData_QueueMarkedTile(CGameData* world, void*, std::uint32_t x,
                                                   std::uint32_t y, std::uint32_t player) {
    Tile& tile = TileAt(world, x, y);
    const std::uint8_t flags = tile.flags;
    if ((flags & 0x10) == 0 || (flags & 0x01) != 0 || tile.owner != player) {
        return;
    }
    PushMarkedTile(world, tile, x, y);
}

// Purpose: Like QueueMarkedTile, for marked tiles of three particular terrain types (probably water or
// other non-land terrain).
void __fastcall CGameData_QueueMarkedTileTerrain5To7(CGameData* world, void*,
                                                              std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAt(world, x, y);
    const std::uint8_t flags = tile.flags;
    const std::uint8_t terrain = tile.terrain;
    if ((flags & 0x10) == 0 || terrain < 5 || terrain > 7 || (flags & 0x80) != 0) {
        return;
    }
    PushMarkedTile(world, tile, x, y);
}

// Purpose: Like QueueMarkedTile, without the owner check.
void __fastcall CGameData_QueueMarkedTileNoOwner(CGameData* world, void*, std::uint32_t x,
                                                          std::uint32_t y) {
    Tile& tile = TileAt(world, x, y);
    const std::uint8_t flags = tile.flags;
    if ((flags & 0x10) == 0 || (flags & 0x01) != 0) {
        return;
    }
    PushMarkedTile(world, tile, x, y);
}

// Purpose: Counts down the world's timers by one; timers that run out are removed. Called once per
// simulation update; probably drives delayed actions.
std::uint32_t __fastcall CGameData_CountDownTimers(CGameData* world, void*) {
    for (std::uint32_t list = 0; list < kTimerLists; ++list) {
        NotificationTimer* const timers = world->notification_timers[list];
        for (std::uint32_t i = 0; i < kTimersPerList; ++i) {
            std::int32_t& timer = timers[i].countdown;
            if (timer == 0) {
                break;
            }
            timer = static_cast<std::int32_t>(static_cast<std::uint32_t>(timer) - 1);  // 32-bit wrap
            if (timer != 0) {
                continue;
            }
            // Remove entry i: move the later ones up (dword by dword), clear
            // the last one's countdown, and look at slot i again.
            for (std::uint32_t k = i; k < kTimersPerList - 1; ++k) {
                timers[k].countdown = timers[k + 1].countdown;
                timers[k].x = timers[k + 1].x;
                timers[k].y = timers[k + 1].y;
            }
            timers[kTimersPerList - 1].countdown = 0;
            --i;
        }
    }
    return 0;  // the only caller ignores EAX
}

// Purpose: Notes that a settler has claimed a goods pile (it expires after 128 steps), so other settlers
// (UpdateSettlers job 0x152, CountOtherPileClaims) know how many units of the pile are already spoken for.
void __fastcall CGameData_AddPileClaim(CGameData* world, void*, std::uint32_t settler, std::uint32_t pile) {
    const auto settler16 = static_cast<std::uint16_t>(settler);
    const auto pile16 = static_cast<std::uint16_t>(pile);
    for (std::uint32_t slot = 0; slot < kPileClaimCount; ++slot) {
        if (world->pile_claims[slot].pile == pile16 && world->pile_claims[slot].settler == settler16) {
            return;
        }
    }
    const std::uint16_t cursor = PileClaimsCursor();
    std::uint32_t slot = cursor == 0 ? kPileClaimCount - 1 : cursor - 1u;
    while (world->pile_claims[slot].pile != 0 || world->pile_claims[slot].settler != 0) {
        slot = slot == 0 ? kPileClaimCount - 1 : slot - 1;
    }
    world->pile_claims[slot].pile = pile16;
    world->pile_claims[slot].settler = settler16;
}

namespace {

// Appends (x, y) to the tile ring (without touching the tile flags).
void PushTile(CGameData* world, std::uint32_t x, std::uint32_t y) {
    std::uint32_t& index = world->tile_ring_index.write;
    world->tile_ring[index].x = static_cast<std::uint16_t>(x);
    world->tile_ring[index].y = static_cast<std::uint16_t>(y);
    index = index + 1 == kTileRingEntries ? 0 : index + 1;
}

}  // namespace

// Purpose: One step of a flood fill: if a tile still has the old region number, give it the new one and
// remember it so its neighbours get checked next.
void __fastcall CGameData_ReplaceTileWord16AndQueue(CGameData* world, void*, std::uint32_t x,
                                                             std::uint32_t y, std::uint32_t expected,
                                                             std::uint32_t value) {
    std::uint16_t& field = TileAt(world, x, y).wide_region;
    if (field == expected) {
        field = static_cast<std::uint16_t>(value);
        PushTile(world, x, y);
    }
}

// Purpose: Like ReplaceTileWord16AndQueue, for the other kind of region number stored in each tile.
void __fastcall CGameData_ReplaceTileByte10AndQueue(CGameData* world, void*, std::uint32_t x,
                                                             std::uint32_t y, std::uint32_t expected,
                                                             std::uint32_t value) {
    std::uint8_t& field = TileAt(world, x, y).walk_region;
    if (field == expected) {
        field = static_cast<std::uint8_t>(value);
        PushTile(world, x, y);
    }
}

// Purpose: Adds an entry to the world's second, smaller event queue (the one QueueEvent checks for
// duplicates; probably events still to be handled, e.g. for areas); an entry of type 4 for the same
// thing that is already queued is not added again.
void __fastcall CGameData_QueuePendingEvent(CGameData* world, void*, std::uint32_t type,
                                                     std::uint32_t a, std::uint32_t b) {
    if (type == kDedupedPendingType) {
        std::uint32_t read = world->pending_event_index.read;
        const std::uint32_t write = world->pending_event_index.write;
        if (read != write) {
            bool found = false;
            do {
                const PendingEvent& entry = world->pending_events[read];
                found = static_cast<std::uint32_t>(entry.type) == kDedupedPendingType &&
                        static_cast<std::uint32_t>(entry.a) == a;
                if (++read == kRingEntries) {
                    read = 0;
                }
            } while (!found && read != write);
            if (found) {
                return;  // the index after the duplicate
            }
        }
    }
    // The write index is read again for every field, as in the original.
    world->pending_events[world->pending_event_index.write].type = static_cast<std::int32_t>(type);
    world->pending_events[world->pending_event_index.write].a = static_cast<std::int32_t>(a);
    world->pending_events[world->pending_event_index.write].b = static_cast<std::int32_t>(b);
    const std::uint32_t next = world->pending_event_index.write + 1;
    world->pending_event_index.write = next;
    if (next == kRingEntries) {
        world->pending_event_index.write = 0;
    }
}

S3RE_HOOK(0x004df0a0, CGameData_AllocBuildingExtra, ValueFn, Original_CGameData_AllocBuildingExtra,
          CGameData_AllocBuildingExtra);
S3RE_HOOK(0x004fefd0, CGameData_AddTimer, decltype(&CGameData_AddTimer),
          Original_CGameData_AddTimer, CGameData_AddTimer);
S3RE_HOOK(0x004e8ad0, CGameData_QueueEvent, decltype(&CGameData_QueueEvent), Original_CGameData_QueueEvent,
          CGameData_QueueEvent);
S3RE_HOOK(0x004e8ba0, CGameData_QueuePendingEvent, decltype(&CGameData_QueuePendingEvent), Original_CGameData_QueuePendingEvent,
          CGameData_QueuePendingEvent);
S3RE_HOOK(0x004e6c40, CGameData_QueueMarkedTile, decltype(&CGameData_QueueMarkedTile), Original_CGameData_QueueMarkedTile,
          CGameData_QueueMarkedTile);
S3RE_HOOK(0x0051ce50, CGameData_QueueMarkedTileTerrain5To7, decltype(&CGameData_QueueMarkedTileTerrain5To7),
          Original_CGameData_QueueMarkedTileTerrain5To7, CGameData_QueueMarkedTileTerrain5To7);
S3RE_HOOK(0x0051d3d0, CGameData_QueueMarkedTileNoOwner, decltype(&CGameData_QueueMarkedTileNoOwner),
          Original_CGameData_QueueMarkedTileNoOwner, CGameData_QueueMarkedTileNoOwner);
S3RE_HOOK(0x0051c560, CGameData_ReplaceTileWord16AndQueue, decltype(&CGameData_ReplaceTileWord16AndQueue),
          Original_CGameData_ReplaceTileWord16AndQueue, CGameData_ReplaceTileWord16AndQueue);
S3RE_HOOK(0x0051c820, CGameData_ReplaceTileByte10AndQueue, decltype(&CGameData_ReplaceTileByte10AndQueue),
          Original_CGameData_ReplaceTileByte10AndQueue, CGameData_ReplaceTileByte10AndQueue);
S3RE_HOOK(0x004fee00, CGameData_CountDownTimers, NoArgFn, Original_CGameData_CountDownTimers,
          CGameData_CountDownTimers);
S3RE_HOOK(0x00510770, CGameData_AddPileClaim, decltype(&CGameData_AddPileClaim),
          Original_CGameData_AddPileClaim, CGameData_AddPileClaim);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

// Up to the end of the pile claims (the last field these functions use).
constexpr std::size_t kTestWorld = offsetof(CGameData, pile_claims) + sizeof(CGameData::pile_claims);

std::uint32_t Relative(std::uint32_t value, CGameData* world) {
    if (value == 0) {  // a function that returns nothing (test::AnyFunction)
        return 0;
    }
    return value - Address(world);
}

// Runs `cases` cases of `call` (which prepares both worlds and returns the
// two EAX values) on the evolving worlds, compares EAX after every case and
// the whole world every 16 cases (a full compare per case would be slow).
template <typename Call>
void Compare(test::Context& ctx, int cases, bool compareEax, Call call) {
    test::WorldPair worlds(ctx, kTestWorld);
    for (int i = 0; i < cases; ++i) {
        std::uint32_t expected = 0;
        std::uint32_t actual = 0;
        call(worlds, expected, actual);
        if ((compareEax && !S3RE_EXPECT_EQ(expected, actual)) ||
            ((i % 16 == 15 || i == cases - 1) && !worlds.Checkpoint(ctx))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (or one of the 15 before it)", i);
            return;
        }
    }
}

// Marks all records of a table used except a few (or none). `setFirst(w,
// record, value)` writes the record's first field (the free marker);
// `highWater(w)` is the table's high-water mark.
template <typename SetFirst, typename HighWater>
void FillTable(test::Context& ctx, test::WorldPair& worlds, std::uint32_t limit, std::uint32_t usedValue,
               std::uint32_t freeValue, SetFirst setFirst, HighWater highWater) {
    const bool full = ctx.rng().Chance(1, 8);
    const std::uint32_t freeA = full ? limit + 1 : 1 + ctx.rng().Below(limit);
    const std::uint32_t freeB = ctx.rng().Chance(1, 4) ? limit - 1 + ctx.rng().Below(2) : freeA;
    for (std::uint32_t record = 1; record <= limit; ++record) {
        const bool isFree = record == freeA || record == freeB;
        const std::uint32_t value = isFree ? freeValue : (usedValue == 0 ? 1 + ctx.rng().Below(0xfe) : usedValue);
        worlds.Both([&](CGameData* w) { setFirst(w, record, value); });
    }
    if (ctx.rng().Chance(1, 2)) {
        const std::uint32_t mark = ctx.rng().Below(limit + 2);
        worlds.Both([&](CGameData* w) { highWater(w) = mark; });
    }
}

void SetUpRings(test::Context& ctx, test::WorldPair& worlds) {
    const std::uint32_t read = ctx.rng().Below(kRingEntries);
    const std::uint32_t write = ctx.rng().Chance(1, 8) ? read : ctx.rng().Below(kRingEntries);
    const std::uint32_t eventWrite = ctx.rng().Chance(1, 8) ? kRingEntries - 1 : ctx.rng().Below(kRingEntries);
    worlds.Both([&](CGameData* w) {
        w->pending_event_index.read = read;
        w->pending_event_index.write = write;
        w->event_index.write = eventWrite;
    });
    // Some pending entries of type 6 with small values, so that matches occur.
    for (int k = 0; k < 4; ++k) {
        const std::uint32_t entry = ctx.rng().Below(kRingEntries);
        const auto a = static_cast<std::int32_t>(ctx.rng().Below(4));
        worlds.Both([&](CGameData* w) {
            w->pending_events[entry].type = kDedupedType;
            w->pending_events[entry].a = a;
        });
    }
}

// Wrong: skips the duplicate check.
std::uint32_t __fastcall WrongQueueEvent(CGameData* world, void*, std::uint32_t type,
                                         std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    if (type == kDedupedType) {
        type = 7;
        CGameData_QueueEvent(world, nullptr, type, a, b, c);
        const std::uint32_t result = 0;
        world->events[(world->event_index.write + kRingEntries - 1) % kRingEntries].type = kDedupedType;
        return result;
    }
    CGameData_QueueEvent(world, nullptr, type, a, b, c);
    return 0;
}

void CompareQueueEvent(test::Context& ctx, QueueEventFn original, QueueEventFn candidate, int cases) {
    Compare(ctx, cases, true, [&](test::WorldPair& worlds, std::uint32_t& expected, std::uint32_t& actual) {
        SetUpRings(ctx, worlds);
        const std::uint32_t type = ctx.rng().Chance(1, 2) ? kDedupedType : ctx.rng().Below(10);
        const std::uint32_t a = ctx.rng().Below(4);
        const std::uint32_t b = ctx.rng().Next32();
        const std::uint32_t c = ctx.rng().Next32();
        expected = original(worlds.original(), nullptr, type, a, b, c);
        actual = candidate(worlds.ours(), nullptr, type, a, b, c);
    });
}

}  // namespace

S3RE_TEST(CGameData_AllocBuildingExtra_MatchesOriginal) {
    Compare(ctx, 200, true, [&](test::WorldPair& worlds, std::uint32_t& expected, std::uint32_t& actual) {
        FillTable(
            ctx, worlds, kBuildingExtraLimit, 0, 0xff,
            [](CGameData* w, std::uint32_t record, std::uint32_t value) {
                w->trades[record].kind = static_cast<std::uint8_t>(value);
            },
            [](CGameData* w) -> std::uint32_t& { return w->trade_high_water; });
        const std::uint32_t value = ctx.rng().Next32();
        expected = Original_CGameData_AllocBuildingExtra(worlds.original(), nullptr, value);
        actual = CGameData_AllocBuildingExtra(worlds.ours(), nullptr, value);
    });
}

S3RE_TEST(CGameData_AddTimer_MatchesOriginal) {
    Compare(ctx, 100, true, [&](test::WorldPair& worlds, std::uint32_t& expected, std::uint32_t& actual) {
        FillTable(
            ctx, worlds, kTimerLimit, 0, 0,
            [](CGameData* w, std::uint32_t record, std::uint32_t value) {
                w->timers[record].type = static_cast<std::uint16_t>(value);
            },
            [](CGameData* w) -> std::uint32_t& { return w->timer_high_water; });
        std::uint32_t v[10];
        for (auto& value : v) {
            value = ctx.rng().Next32();
        }
        expected = Relative((Original_CGameData_AddTimer(worlds.original(), nullptr, v[0], v[1], v[2],
                                                                     v[3], v[4], v[5], v[6], v[7], v[8], v[9]), 0u),
                            worlds.original());
        actual = Relative((CGameData_AddTimer(worlds.ours(), nullptr, v[0], v[1], v[2], v[3], v[4],
                                                          v[5], v[6], v[7], v[8], v[9]), 0u),
                          worlds.ours());
    });
}

S3RE_TEST(CGameData_QueueEvent_MatchesOriginal) {
    CompareQueueEvent(ctx, test::AnyFunction(Original_CGameData_QueueEvent), test::AnyFunction(&CGameData_QueueEvent), 2000);
}
S3RE_TEST(CGameData_QueueEvent_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareQueueEvent(probe, test::AnyFunction(Original_CGameData_QueueEvent), &WrongQueueEvent, 500);
    S3RE_EXPECT(probe.failures() > 0);
}

namespace {

// Wrong: checks for duplicates of type 6 instead of 4.
std::uint32_t __fastcall WrongQueuePendingEvent(CGameData* world, void* edx, std::uint32_t type, std::uint32_t a,
                                                std::uint32_t b) {
    if (type == kDedupedPendingType || type == kDedupedType) {
        const std::uint32_t write = world->pending_event_index.write;
        CGameData_QueuePendingEvent(world, edx, type ^ 4 ^ 6, a, b);
        const std::uint32_t result = 0;
        if (world->pending_event_index.write != write) {
            world->pending_events[write].type = static_cast<std::int32_t>(type);
        }
        return result;
    }
    CGameData_QueuePendingEvent(world, edx, type, a, b);
    return 0;
}

void CompareQueuePendingEvent(test::Context& ctx, QueuePendingEventFn candidate, int cases) {
    Compare(ctx, cases, true, [&](test::WorldPair& worlds, std::uint32_t& expected, std::uint32_t& actual) {
        SetUpRings(ctx, worlds);
        for (int k = 0; k < 4; ++k) {
            const std::uint32_t entry = ctx.rng().Below(kRingEntries);
            const auto a = static_cast<std::int32_t>(ctx.rng().Below(4));
            worlds.Both([&](CGameData* w) {
                w->pending_events[entry].type = kDedupedPendingType;
                w->pending_events[entry].a = a;
            });
        }
        if (ctx.rng().Chance(1, 8)) {
            worlds.Both([&](CGameData* w) { w->pending_event_index.write = kRingEntries - 1; });
        }
        const std::uint32_t type = ctx.rng().Chance(1, 2) ? kDedupedPendingType
                                   : ctx.rng().Chance(1, 3) ? kDedupedType
                                                            : ctx.rng().Below(10);
        const std::uint32_t a = ctx.rng().Below(4);
        const std::uint32_t b = ctx.rng().Next32();
        expected = (Original_CGameData_QueuePendingEvent(worlds.original(), nullptr, type, a, b), 0u);
        actual = candidate(worlds.ours(), nullptr, type, a, b);
    });
}

void SetTileRingWrite(test::Context& ctx, test::WorldPair& worlds) {
    const std::uint32_t write = ctx.rng().Chance(1, 8) ? kTileRingEntries - 1 : ctx.rng().Below(kTileRingEntries);
    worlds.Both([&](CGameData* w) { w->tile_ring_index.write = write; });
}

}  // namespace

S3RE_TEST(CGameData_QueuePendingEvent_MatchesOriginal) {
    CompareQueuePendingEvent(ctx, test::AnyFunction(&CGameData_QueuePendingEvent), 2000);
}
S3RE_TEST(CGameData_QueuePendingEvent_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareQueuePendingEvent(probe, &WrongQueuePendingEvent, 500);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(CGameData_QueueMarkedTile_MatchesOriginal) {
    Compare(ctx, 2000, false, [&](test::WorldPair& worlds, std::uint32_t& expected, std::uint32_t& actual) {
        const std::uint32_t x = ctx.rng().Below(384);
        const std::uint32_t y = ctx.rng().Below(384);
        const std::uint32_t player = ctx.rng().Chance(1, 16) ? ctx.rng().Next32() : ctx.rng().Below(4);
        const auto owner = static_cast<std::uint8_t>(ctx.rng().Below(4));
        worlds.Both([&](CGameData* w) { w->tiles[x][y].owner = owner; });
        SetTileRingWrite(ctx, worlds);
        expected = (Original_CGameData_QueueMarkedTile(worlds.original(), nullptr, x, y, player), 0u);
        actual = (CGameData_QueueMarkedTile(worlds.ours(), nullptr, x, y, player), 0u);
    });
}

namespace {

using QueueTileFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x, std::uint32_t y);

// Wrong: accepts terrain 4 too.
std::uint32_t __fastcall WrongQueueMarkedTileTerrain5To7(CGameData* world, void* edx,
                                                         std::uint32_t x, std::uint32_t y) {
    std::uint8_t& terrain = TileAt(world, x, y).terrain;
    if (terrain == 4) {
        terrain = 5;
        CGameData_QueueMarkedTileTerrain5To7(world, edx, x, y);
        terrain = 4;
        return 0;
    }
    return (CGameData_QueueMarkedTileTerrain5To7(world, edx, x, y), 0u);
}

void CompareQueueTile(test::Context& ctx, QueueTileFn original, QueueTileFn candidate, int cases) {
    Compare(ctx, cases, false, [&](test::WorldPair& worlds, std::uint32_t& expected, std::uint32_t& actual) {
        const std::uint32_t x = ctx.rng().Below(384);
        const std::uint32_t y = ctx.rng().Below(384);
        const auto terrain =
            static_cast<std::uint8_t>(ctx.rng().Chance(1, 8) ? ctx.rng().Next32() : 3 + ctx.rng().Below(6));
        worlds.Both([&](CGameData* w) { w->tiles[x][y].terrain = terrain; });
        SetTileRingWrite(ctx, worlds);
        expected = original(worlds.original(), nullptr, x, y);
        actual = candidate(worlds.ours(), nullptr, x, y);
    });
}

}  // namespace

S3RE_TEST(CGameData_QueueMarkedTileTerrain5To7_MatchesOriginal) {
    CompareQueueTile(ctx, test::AnyFunction(Original_CGameData_QueueMarkedTileTerrain5To7),
                     test::AnyFunction(&CGameData_QueueMarkedTileTerrain5To7), 2000);
}
S3RE_TEST(CGameData_QueueMarkedTileTerrain5To7_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareQueueTile(probe, test::AnyFunction(Original_CGameData_QueueMarkedTileTerrain5To7),
                     &WrongQueueMarkedTileTerrain5To7, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}
S3RE_TEST(CGameData_QueueMarkedTileNoOwner_MatchesOriginal) {
    CompareQueueTile(ctx, test::AnyFunction(Original_CGameData_QueueMarkedTileNoOwner),
                     test::AnyFunction(&CGameData_QueueMarkedTileNoOwner), 2000);
}

namespace {

// Wrong: compares only the low byte of `expected` with a small word.
std::uint32_t __fastcall WrongReplaceTileWord16AndQueue(CGameData* world, void* edx, std::uint32_t x,
                                                        std::uint32_t y, std::uint32_t expected,
                                                        std::uint32_t value) {
    const std::uint16_t field = TileAt(world, x, y).wide_region;
    return (CGameData_ReplaceTileWord16AndQueue(world, edx, x, y, field <= 0xff ? expected & 0xff : expected,
                                               value), 0u);
}

// `wideRegion`: the word wide_region (+0x16), else the byte walk_region (+0x10).
void CompareReplaceTile(test::Context& ctx, ReplaceTileFn original, ReplaceTileFn candidate, bool wideRegion,
                        int cases) {
    Compare(ctx, cases, false, [&](test::WorldPair& worlds, std::uint32_t& expected, std::uint32_t& actual) {
        const std::uint32_t x = ctx.rng().Below(384);
        const std::uint32_t y = ctx.rng().Below(384);
        const std::uint32_t current = ctx.rng().Below(4);
        worlds.Both([&](CGameData* w) {
            if (wideRegion) {
                w->tiles[x][y].wide_region = static_cast<std::uint16_t>(current);
            } else {
                w->tiles[x][y].walk_region = static_cast<std::uint8_t>(current);
            }
        });
        // Mostly small values (often equal); sometimes high bits set.
        std::uint32_t want = ctx.rng().Below(4);
        if (ctx.rng().Chance(1, 8)) {
            want |= ctx.rng().Next32() & ~0xffu;
        }
        const std::uint32_t value = ctx.rng().Next32();
        SetTileRingWrite(ctx, worlds);
        expected = original(worlds.original(), nullptr, x, y, want, value);
        actual = candidate(worlds.ours(), nullptr, x, y, want, value);
    });
}

}  // namespace

S3RE_TEST(CGameData_ReplaceTileWord16AndQueue_MatchesOriginal) {
    CompareReplaceTile(ctx, test::AnyFunction(Original_CGameData_ReplaceTileWord16AndQueue),
                       test::AnyFunction(&CGameData_ReplaceTileWord16AndQueue), true, 2000);
}
S3RE_TEST(CGameData_ReplaceTileWord16AndQueue_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareReplaceTile(probe, test::AnyFunction(Original_CGameData_ReplaceTileWord16AndQueue), &WrongReplaceTileWord16AndQueue,
                       true, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}
S3RE_TEST(CGameData_ReplaceTileByte10AndQueue_MatchesOriginal) {
    CompareReplaceTile(ctx, test::AnyFunction(Original_CGameData_ReplaceTileByte10AndQueue),
                       test::AnyFunction(&CGameData_ReplaceTileByte10AndQueue), false, 2000);
}

S3RE_TEST(CGameData_CountDownTimers_MatchesOriginal) {
    Compare(ctx, 300, false, [&](test::WorldPair& worlds, std::uint32_t& expected, std::uint32_t& actual) {
        // Small timer values (many expire) with a zero somewhere in most lists.
        for (std::uint32_t entry = 0; entry < kTimerLists * kTimersPerList; ++entry) {
            if (ctx.rng().Chance(1, 2)) {
                const auto countdown = static_cast<std::int32_t>(ctx.rng().Below(4));
                worlds.Both([&](CGameData* w) {
                    w->notification_timers[entry / kTimersPerList][entry % kTimersPerList].countdown = countdown;
                });
            }
        }
        expected = Original_CGameData_CountDownTimers(worlds.original(), nullptr);
        actual = CGameData_CountDownTimers(worlds.ours(), nullptr);
    });
}

S3RE_TEST(CGameData_AddPileClaim_MatchesOriginal) {
    // The cursor is an S3.EXE global; the test sets it and restores it.
    std::uint16_t& cursor = g_pileClaimsCursor;
    const std::uint16_t saved = cursor;
    Compare(ctx, 3000, false, [&](test::WorldPair& worlds, std::uint32_t& expected, std::uint32_t& actual) {
        cursor = static_cast<std::uint16_t>(ctx.rng().Below(kPileClaimCount));
        // Small numbers so that the list contains the claim now and then;
        // keep at least one empty slot (the original would loop forever).
        for (std::uint32_t slot = 0; slot < kPileClaimCount; ++slot) {
            const bool empty = ctx.rng().Chance(1, 16);
            const auto first = empty ? std::uint16_t{0} : static_cast<std::uint16_t>(ctx.rng().Below(8));
            const auto second = empty ? std::uint16_t{0} : static_cast<std::uint16_t>(ctx.rng().Below(8));
            worlds.Both([&](CGameData* w) {
                w->pile_claims[slot].pile = first;
                w->pile_claims[slot].settler = second;
            });
        }
        const std::uint32_t emptySlot = ctx.rng().Below(kPileClaimCount);
        worlds.Both([&](CGameData* w) {
            w->pile_claims[emptySlot].pile = 0;
            w->pile_claims[emptySlot].settler = 0;
        });
        const std::uint32_t settler = ctx.rng().Chance(1, 8) ? ctx.rng().Next32() : ctx.rng().Below(8);
        const std::uint32_t pile = ctx.rng().Chance(1, 8) ? ctx.rng().Next32() : ctx.rng().Below(8);
        expected = (Original_CGameData_AddPileClaim(worlds.original(), nullptr, settler, pile), 0u);
        actual = (CGameData_AddPileClaim(worlds.ours(), nullptr, settler, pile), 0u);
    });
    cursor = saved;
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

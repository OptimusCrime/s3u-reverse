// Small tables, rings and timers in the world object: trade records, timed events, the event rings, the notification timers,
// the thieves' pile claims and the steps of the flood fills (flood_fills.cpp), which use the tile ring as their queue.
//
// An event of type 6 (QueueEvent) or 4 (QueuePendingEvent) is not queued again while one for the same number is pending.

#include "game/globals.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

using layout::NotificationTimer;
using layout::PendingEvent;
using layout::Tile;
using layout::Timer;
using layout::Trade;

namespace {

constexpr std::uint32_t kBuildingExtraLimit = layout::kMaxTrade + 1;  // 999: never used
constexpr std::uint32_t kTimerLimit = layout::kMaxTimer + 1;          // 9999: never used

constexpr std::uint32_t kRingEntries = 1000;
constexpr std::uint32_t kDedupedType = 6;
constexpr std::uint32_t kDedupedPendingType = 4;

constexpr std::uint32_t kTileRingEntries = 10000;

constexpr std::uint32_t kTimerLists = 42;
constexpr std::uint32_t kTimersPerList = 10;

constexpr std::uint32_t kPileClaimCount = 0x80;

std::uint16_t PileClaimsCursor() { return g_pileClaimsCursor; }

// The tile (x, y) (wrapping, not range-checked).
Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) { return TileAtOffset(world, TileOffset(x, y)); }

}  // namespace

// 0x4df0a0: Finds a free record in a table of extra data that some buildings need (probably for production or storage
// details) and initialises it.
std::uint32_t CGameData::AllocBuildingExtra(std::uint32_t value) {
    std::uint32_t record = 1;
    while (trades[record].kind != 0xff) {
        if (record == kBuildingExtraLimit) {
            return 0;
        }
        ++record;
    }
    if (record == kBuildingExtraLimit) {
        return 0;
    }
    if (record > trade_high_water) {
        trade_high_water = record;
    }
    Trade& trade = trades[record];
    trade.kind = static_cast<std::uint8_t>(value);
    trade.mode = 1;
    // The words +0x2..+0x10 in address order: route_x[0..3], route_y[0..3].
    for (std::uint16_t& word : trade.route_x) {
        word = 0xffff;
    }
    for (std::uint16_t& word : trade.route_y) {
        word = 0xffff;
    }
    std::memset(trade.ordered, 0, sizeof(Trade) - offsetof(Trade, ordered));
    return record;
}

// 0x4fefd0: Finds a free record in a table of small 20-byte records (purpose unknown) and stores ten values in it.
void CGameData::AddTimer(std::uint32_t a0, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                         std::uint32_t a5, std::uint32_t a6, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9) {
    std::uint32_t record = 1;
    while (timers[record].type != 0 && record != kTimerLimit) {
        ++record;
    }
    if (record == kTimerLimit) {
        return;
    }
    if (record > timer_high_water) {
        timer_high_water = record;
    }
    Timer& effect = timers[record];
    effect.type = static_cast<std::uint16_t>(a0);
    effect.countdown = static_cast<std::uint16_t>(a1);
    const std::uint32_t params[] = {a2, a3, a4, a5, a6, a7, a8, a9};
    for (std::uint32_t i = 0; i < 8; ++i) {
        effect.params[i] = static_cast<std::uint16_t>(params[i]);
    }
}

// 0x4e8ad0: Adds an event to the world's event queue (e.g. 'settler changed', 'building finished'), from which other
// parts of the game (probably the UI, sound and messages) learn what happened. Some duplicate events are skipped.
void CGameData::QueueEvent(std::uint32_t type, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    if (type == kDedupedType) {
        std::uint32_t read = pending_event_index.read;
        const std::uint32_t write = pending_event_index.write;
        if (read != write) {
            bool found = false;
            do {
                const PendingEvent& entry = pending_events[read];
                found =
                    static_cast<std::uint32_t>(entry.type) == kDedupedType && static_cast<std::uint32_t>(entry.a) == a;
                if (++read == kRingEntries) {
                    read = 0;
                }
            } while (!found && read != write);
            if (found) {
                return;  // the index after the duplicate
            }
        }
    }
    events[event_index.write].type = static_cast<std::int32_t>(type);
    events[event_index.write].a = static_cast<std::int32_t>(a);
    events[event_index.write].b = static_cast<std::int32_t>(b);
    events[event_index.write].c = static_cast<std::int32_t>(c);
    const std::uint32_t next = event_index.write + 1;
    event_index.write = next == kRingEntries ? 0 : next;
}

namespace {

// Appends (x, y) to the tile ring and clears the tile's mark.
void PushMarkedTile(CGameData* world, Tile& tile, std::uint32_t x, std::uint32_t y) {
    world->tile_ring[world->tile_ring_index.write].x = static_cast<std::uint16_t>(x);
    world->tile_ring[world->tile_ring_index.write].y = static_cast<std::uint16_t>(y);
    tile.flags &= 0xef;
    const std::uint32_t next = world->tile_ring_index.write + 1;
    world->tile_ring_index.write = next == kTileRingEntries ? 0 : next;
}

}  // namespace

// 0x4e6c40: One step of a flood fill over a player's marked tiles: queues a neighbour if it is marked and belongs to
// that player, and unmarks it so it is visited only once.
void CGameData::QueueMarkedTile(std::uint32_t x, std::uint32_t y, std::uint32_t player) {
    Tile& tile = TileAt(this, x, y);
    const std::uint8_t flags = tile.flags;
    if ((flags & 0x10) == 0 || (flags & 0x01) != 0 || tile.owner != player) {
        return;
    }
    PushMarkedTile(this, tile, x, y);
}

// 0x51ce50: Like QueueMarkedTile, for marked tiles of three particular terrain types (probably water or other non-land
// terrain).
void CGameData::QueueMarkedTileTerrain5To7(std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAt(this, x, y);
    const std::uint8_t flags = tile.flags;
    const std::uint8_t terrain = tile.terrain;
    if ((flags & 0x10) == 0 || terrain < 5 || terrain > 7 || (flags & 0x80) != 0) {
        return;
    }
    PushMarkedTile(this, tile, x, y);
}

// 0x51d3d0: Like QueueMarkedTile, without the owner check.
void CGameData::QueueMarkedTileNoOwner(std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAt(this, x, y);
    const std::uint8_t flags = tile.flags;
    if ((flags & 0x10) == 0 || (flags & 0x01) != 0) {
        return;
    }
    PushMarkedTile(this, tile, x, y);
}

// 0x4fee00: Counts down the world's timers by one; timers that run out are removed. Called once per simulation update;
// probably drives delayed actions.
std::uint32_t CGameData::CountDownTimers() {
    for (std::uint32_t list = 0; list < kTimerLists; ++list) {
        NotificationTimer* const timers = notification_timers[list];
        for (std::uint32_t i = 0; i < kTimersPerList; ++i) {
            std::int32_t& timer = timers[i].countdown;
            if (timer == 0) {
                break;
            }
            timer = static_cast<std::int32_t>(static_cast<std::uint32_t>(timer) - 1);  // 32-bit wrap
            if (timer != 0) {
                continue;
            }
            // Remove entry i: move the later ones up, clear the last one's countdown, and look at slot i again.
            for (std::uint32_t k = i; k < kTimersPerList - 1; ++k) {
                timers[k].countdown = timers[k + 1].countdown;
                timers[k].x = timers[k + 1].x;
                timers[k].y = timers[k + 1].y;
            }
            timers[kTimersPerList - 1].countdown = 0;
            --i;
        }
    }
    return 0;
}

// 0x510770: Notes that a settler has claimed a goods pile (it expires after 128 steps), so other settlers
// (UpdateSettlers job 0x152, CountOtherPileClaims) know how many units of the pile are already spoken for.
void CGameData::AddPileClaim(std::uint32_t settler, std::uint32_t pile) {
    const auto settler16 = static_cast<std::uint16_t>(settler);
    const auto pile16 = static_cast<std::uint16_t>(pile);
    for (std::uint32_t slot = 0; slot < kPileClaimCount; ++slot) {
        if (pile_claims[slot].pile == pile16 && pile_claims[slot].settler == settler16) {
            return;
        }
    }
    const std::uint16_t cursor = PileClaimsCursor();
    std::uint32_t slot = cursor == 0 ? kPileClaimCount - 1 : cursor - 1u;
    while (pile_claims[slot].pile != 0 || pile_claims[slot].settler != 0) {
        slot = slot == 0 ? kPileClaimCount - 1 : slot - 1;
    }
    pile_claims[slot].pile = pile16;
    pile_claims[slot].settler = settler16;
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

// 0x51c560: One step of a flood fill: if a tile still has the old region number, give it the new one and remember it so
// its neighbours get checked next.
void CGameData::ReplaceTileWord16AndQueue(std::uint32_t x, std::uint32_t y, std::uint32_t expected,
                                          std::uint32_t value) {
    std::uint16_t& field = TileAt(this, x, y).wide_region;
    if (field == expected) {
        field = static_cast<std::uint16_t>(value);
        PushTile(this, x, y);
    }
}

// 0x51c820: Like ReplaceTileWord16AndQueue, for the other kind of region number stored in each tile.
void CGameData::ReplaceTileByte10AndQueue(std::uint32_t x, std::uint32_t y, std::uint32_t expected,
                                          std::uint32_t value) {
    std::uint8_t& field = TileAt(this, x, y).walk_region;
    if (field == expected) {
        field = static_cast<std::uint8_t>(value);
        PushTile(this, x, y);
    }
}

// 0x4e8ba0: Adds an entry to the world's second, smaller event queue (the one QueueEvent checks for duplicates;
// probably events still to be handled, e.g. for areas); an entry of type 4 for the same thing that is already queued is
// not added again.
void CGameData::QueuePendingEvent(std::uint32_t type, std::uint32_t a, std::uint32_t b) {
    if (type == kDedupedPendingType) {
        std::uint32_t read = pending_event_index.read;
        const std::uint32_t write = pending_event_index.write;
        if (read != write) {
            bool found = false;
            do {
                const PendingEvent& entry = pending_events[read];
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
    pending_events[pending_event_index.write].type = static_cast<std::int32_t>(type);
    pending_events[pending_event_index.write].a = static_cast<std::int32_t>(a);
    pending_events[pending_event_index.write].b = static_cast<std::int32_t>(b);
    const std::uint32_t next = pending_event_index.write + 1;
    pending_event_index.write = next;
    if (next == kRingEntries) {
        pending_event_index.write = 0;
    }
}

S3RE_METHOD(0x004df0a0, CGameData::AllocBuildingExtra);
S3RE_METHOD(0x004fefd0, CGameData::AddTimer);
S3RE_METHOD(0x004e8ad0, CGameData::QueueEvent);
S3RE_METHOD(0x004e8ba0, CGameData::QueuePendingEvent);
S3RE_METHOD(0x004e6c40, CGameData::QueueMarkedTile);
S3RE_METHOD(0x0051ce50, CGameData::QueueMarkedTileTerrain5To7);
S3RE_METHOD(0x0051d3d0, CGameData::QueueMarkedTileNoOwner);
S3RE_METHOD(0x0051c560, CGameData::ReplaceTileWord16AndQueue);
S3RE_METHOD(0x0051c820, CGameData::ReplaceTileByte10AndQueue);
S3RE_METHOD(0x004fee00, CGameData::CountDownTimers);
S3RE_METHOD(0x00510770, CGameData::AddPileClaim);

}  // namespace s3re::game

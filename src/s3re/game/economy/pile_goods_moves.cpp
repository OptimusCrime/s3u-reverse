// Goods piles changed by settler jobs.

#include "game/debug_log.h"
#include "game/enums/goods.h"
#include "game/enums/piles.h"
#include "game/enums/job_ids.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

using layout::Area;
using layout::MapOffset;
using layout::Pile;
using layout::Settler;
using layout::Tile;

using Job = SettlerJob;

constexpr std::uint8_t kPileFull = 8;            // units a dropped pile holds
constexpr std::uint32_t kOffsetEntries = 10000;  // DropGoodNear's search radius, in offset-table entries
constexpr std::uint32_t kNewPileLag = 37;        // entries of radius 0..3
constexpr std::uint8_t kFreeSettler = 0xff;      // Settler::owner of a free record

// Tile flags 0x01..0x08 (blocked, claimed, 0x04, building footprint): no
// new dropped pile goes there.
constexpr std::uint8_t kTileFlagsNoNewPile = 0x0f;

// A trade ring pile's `leaving` byte counts units leaving in the low nibble
// (the high one counts arrivals, see settler_idle.cpp).
constexpr std::uint8_t kTradeRingLeavingMask = 0x0f;

// The tile a pile lies on.
Tile& PileTile(CGameData* world, const Pile& pile) { return TileAtOffset(world, TileOffset(pile.x, pile.y)); }

// Puts `pile` at the head of the list whose head word is `head`.
void PushFront(CGameData* world, std::uint32_t pile, std::uint16_t& head) {
    Pile& p = world->piles[pile];
    const std::uint16_t first = head;
    p.next = first;
    if (first != 0) {
        world->piles[first].prev = static_cast<std::uint16_t>(pile);
    }
    p.prev = 0;
    head = static_cast<std::uint16_t>(pile);
}

}  // namespace

// 0x5061b0: An empty pile slot (e.g. a building's output place) gets a goods type again: it moves from its area's list
// of empty piles to the list of piles of that goods type, where carriers look.
void CGameData::SetPileGood(std::uint32_t pile, std::uint32_t good) {
    Pile& p = piles[pile];
    const std::uint32_t area = PileTile(this, p).area;
    Area& record = areas[area];
    // Leave the empty list (a pile without a previous link is taken to be
    // its head, whatever its goods type).
    if (p.prev != 0) {
        piles[p.prev].next = p.next;
    } else {
        record.pile_list = p.next;
    }
    if (p.next != 0) {
        piles[p.next].prev = p.prev;
    }
    p.good = Truncated<Good>(good);
    const std::uint16_t head = record.piles_by_goods[good & 0xff];
    p.next = head;
    if (head != 0) {
        piles[head].prev = static_cast<std::uint16_t>(pile);
    }
    p.prev = 0;
    record.piles_by_goods[Value(p.good)] = static_cast<std::uint16_t>(pile);
}

namespace {

// 0x5046b0, part (1): adds units to the dropped pile on (tx, ty), if it is
// one of the goods type with room. Returns the units left.
std::uint32_t AddToDroppedPile(CGameData* world, std::uint32_t good, std::uint32_t remaining, std::uint32_t tx,
                               std::uint32_t ty) {
    const Tile& tile = TileAtOffset(world, TileOffset(tx, ty));
    const std::uint32_t pile = tile.object_number;
    if (pile == 0 || (tile.flags & layout::kTileHasBuilding) != 0) {
        return remaining;
    }
    Pile& p = world->piles[pile];
    if (Value(p.good) != good || p.art != PileKind::Dropped || p.amount >= kPileFull) {
        return remaining;
    }
    if (p.amount == p.leaving) {
        // All units were spoken for, so the pile was out of its goods list:
        // list it again.
        PushFront(world, pile, world->areas[PileTile(world, p).area].piles_by_goods[Value(p.good)]);
    }
    const std::uint32_t had = p.amount;
    if (had + remaining <= kPileFull) {
        p.amount = static_cast<std::uint8_t>(p.amount + remaining);
        world->AddPlayerCounter(PileTile(world, p).owner, good, remaining);
        return 0;
    }
    world->AddPlayerCounter(PileTile(world, p).owner, good, kPileFull - had);
    const std::uint32_t now = p.amount;
    p.amount = kPileFull;
    return remaining + now - kPileFull;
}

// Whether a new dropped pile may go on the tile at (nx, ny): on the map, free of flags 0x0f, settlers, piles and buildings,
// with a walk region, and no pile or building on its six neighbours.
bool CanPlaceNewPile(CGameData* world, std::uint32_t nx, std::uint32_t ny) {
    if (world->IsOnMap(nx, ny) == 0) {
        return false;
    }
    const std::uint32_t at = TileOffset(nx, ny);
    const Tile& tile = TileAtOffset(world, at);
    if ((tile.flags & kTileFlagsNoNewPile) != 0 || tile.settler != 0 || tile.walk_region == 0 ||
        tile.object_number != 0) {
        return false;
    }
    static constexpr std::uint32_t kNeighbours[] = {
        kTileRowBytes,   0u - kTileRowBytes,         kTileBytes,
        0u - kTileBytes, kTileRowBytes + kTileBytes, 0u - kTileRowBytes - kTileBytes};
    for (const std::uint32_t step : kNeighbours) {
        if (TileAtOffset(world, at + step).object_number != 0) {
            return false;
        }
    }
    return true;
}

}  // namespace

// 0x5046b0: Puts goods on the ground near a place (e.g. what a settler carried when it lost its job, or what is left of
// a destroyed building): first onto nearby dropped piles of the same goods, then as new piles on free tiles further
// out.
void CGameData::DropGoodNear(std::uint32_t good, std::uint32_t amount, std::uint32_t x, std::uint32_t y) {
    std::uint32_t remaining = amount;
    for (std::uint32_t i = 0; remaining != 0 && i < kOffsetEntries; ++i) {
        const MapOffset& offset = offsets[i];
        const std::uint32_t tx = static_cast<std::uint32_t>(offset.dx) + x;
        const std::uint32_t ty = static_cast<std::uint32_t>(offset.dy) + y;
        if (this->IsOnMap(tx, ty) != 0) {
            remaining = AddToDroppedPile(this, good, remaining, tx, ty);
        }
        // New piles trail the search by 37 entries, so nearby piles are
        // filled first.
        if (remaining == 0 || i < kNewPileLag) {
            continue;
        }
        const MapOffset& back = offsets[i - kNewPileLag];
        const std::uint32_t nx = static_cast<std::uint32_t>(back.dx) + x;
        const std::uint32_t ny = static_cast<std::uint32_t>(back.dy) + y;
        if (!CanPlaceNewPile(this, nx, ny)) {
            continue;
        }
        const std::uint32_t created = CreatePile(nx, ny, good, remaining, Value(PileKind::Dropped));
        AddPlayerCounter(PileTile(this, piles[created]).owner, good, remaining);
        remaining = 0;
    }
}

// 0x505820: A settler takes one unit from a pile it had reserved: the pile shrinks; an empty storehouse pile is kept
// (and gets its storehouse's goods type back), an empty pile on the ground goes away.
void CGameData::TakeGoodFromPile(std::uint32_t pile) {
    Pile& p = piles[pile];
    p.leaving = static_cast<std::uint8_t>(p.leaving - 1);
    p.amount = static_cast<std::uint8_t>(p.amount - 1);
    if (p.art == PileKind::Storehouse) {
        if (p.amount != 0 || p.coming != 0) {
            return;
        }
        const std::uint32_t goods = PileNeighbourBuildingByteE(pile);
        const std::uint32_t argument = (pile & 0xffffff00u) | (goods & 0xff);
        if ((goods & 0xff) == Value(Good::Empty)) {
            MakePileEmpty(pile);
            return;
        }
        MakePileEmpty(pile);
        SetPileGood(pile, argument);
        return;
    }
    if (p.amount != 0 || p.art != PileKind::Dropped) {
        return;
    }
    RemovePileFromTile(pile);
}

namespace {

// The jobs of a settler on its way to fetch from a pile (or at it).
bool IsFetchJob(Job job) {
    return job == Job::CarrierWalkToPile || job == Job::CarrierAtPile || job == Job::CarrierPickUp ||
           job == Job::CarrierWalkToSourcePile || job == Job::CarrierAtSourcePile || job == Job::CarrierWalkToTool ||
           job == Job::CarrierTakeTool;
}

bool TargetsPile(const Settler& settler, const Pile& pile) {
    return settler.target_x == pile.x && settler.target_y == pile.y;
}

// Cancels the first settler (1..high-water mark) on its way to fetch from
// the pile's tile (a job of IsFetchJob, target = the pile's position).
void CancelFirstFetcher(CGameData* world, const Pile& p) {
    for (std::uint32_t s = 1; s <= world->settler_high_water; ++s) {
        const Settler& settler = world->settlers[s];
        if (settler.owner != kFreeSettler && IsFetchJob(settler.job) && TargetsPile(settler, p)) {
            world->ResetSettlerToIdle(s);
            return;
        }
    }
}

// A trade ring pile: the first donkey fetching there (jobs 307/308) is
// sent back idle, or gives up the second unit he meant to take.
void CancelFirstTradeRingFetcher(CGameData* world, std::uint32_t pile) {
    const Pile& p = world->piles[pile];
    for (std::uint32_t s = 1; s <= world->settler_high_water; ++s) {
        Settler& settler = world->settlers[s];
        if (settler.owner != kFreeSettler && TargetsPile(settler, p) &&
            (settler.job == Job::DonkeyWalkToPile || settler.job == Job::DonkeyLoad)) {
            if (settler.second_unit == 0) {
                world->ResetSettlerToIdle(s);
            } else {
                settler.second_unit = 0;
                world->PileDecAmountLeaving(pile);
            }
            return;
        }
    }
}

}  // namespace

// 0x505c20: A thief takes one unit from a pile. If every unit is already promised to a carrier, the first carrier on its way
// there is sent back idle; a building's order pile that is fully promised can't be robbed. Returns whether the theft worked
// (the low byte).
std::uint32_t CGameData::StealGoodFromPile(std::uint32_t pile) {
    Pile& p = piles[pile];
    if (p.amount == 0) {
        return (pile * 7u) & 0xffffff00u;
    }
    const std::int32_t free = static_cast<std::int32_t>(p.amount) - static_cast<std::int32_t>(p.leaving);
    const PileKind kind = p.art;
    if (Value(p.art) <= kLastStoragePileKind || kind == PileKind::Output) {
        if (free <= 0) {
            if (p.leaving == 0) {
                return kind == PileKind::Output ? 0 : 1;
            }
            CancelFirstFetcher(this, p);
        }
    } else if (kind == PileKind::TradeRing) {
        const std::uint32_t leaving = p.leaving & kTradeRingLeavingMask;
        if (static_cast<std::int32_t>(p.amount) - static_cast<std::int32_t>(leaving) <= 0) {
            if (leaving == 0) {
                return 0;
            }
            CancelFirstTradeRingFetcher(this, pile);
        }
    } else if (kind == PileKind::Order) {
        if (free <= 0) {
            DebugLog(texts::kOrderPileFull);
            return 0;
        }
    } else if (kind == PileKind::Dropped) {
        if (free <= 0 && p.leaving != 0) {
            CancelFirstFetcher(this, p);
        }
    } else {
        return 1;  // kinds 51..251 (0x33..0xfb): nothing happens
    }
    PileIncAmountLeaving(pile);
    TakeGoodFromPile(pile);
    return 1;
}

S3RE_METHOD(0x00505c20, CGameData::StealGoodFromPile);
S3RE_METHOD(0x00505820, CGameData::TakeGoodFromPile);
S3RE_METHOD(0x005061b0, CGameData::SetPileGood);
S3RE_METHOD(0x005046b0, CGameData::DropGoodNear);

}  // namespace s3re::game

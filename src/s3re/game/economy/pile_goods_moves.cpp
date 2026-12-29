// Goods piles changed by settler jobs (UpdateSettlers callees, package B).
//
// Pile kinds (Pile::art, PileKind in enums.h): 0 storehouse, 0xfc trade
// ring, 0xfd order (a building's input), 0xfe dropped, 0xff output.
//
// CGameData::SetPileGood (0x005061b0): (pile, good): the pile (an empty
//   pile record, kept in its area's list of empty piles +0x8) leaves that
//   list, gets the goods type `good` (byte +0x0) and goes to the head of
//   its area's list for that goods type (area = the area word of the
//   pile's tile). The unlink does not look at the old goods type: a pile
//   without a previous link is assumed to be the empty list's head. EAX =
//   area * 0x170 + the new goods byte (the original's index arithmetic;
//   one caller tail-returns it). ret 8. Callers: MakePileEmpty's
//   counterpart in 0x4dfb40, 0x5052c0, TakeGoodFromPile 0x505820,
//   ResetSettlerToIdle 0x50cf50.
// CGameData::DropGoodNear (0x005046b0): (good, amount, x, y): puts
//   `amount` units of a goods type on the ground near (x, y). Walks the
//   offset table (entries 0..9999, nearest first) while units are left:
//   (1) a tile on the map holding a pile (no building flag) of the same
//   goods type, kind 0xfe (dropped goods) and fewer than 8 units takes as
//   many as fit up to 8; a pile whose units were all leaving (amount ==
//   leaving, so it was out of its area's goods list) goes back to the head
//   of that list first. (2) From entry 37 on (the tiles of radius 3 and
//   more), if units are left, the tile of entry i - 37 gets a new pile
//   (CreatePile kind 0xfe) with all remaining units if it is on the map,
//   without flags 0x0f, settler, pile/building number, with a walk region,
//   and none of its six neighbours holds a pile or building. Each change
//   adds the units to the goods counter of the owner of the pile's tile
//   (AddPlayerCounter). Units that find no place within 10,000 entries are
//   lost. EAX: callers don't use it. ret 0x10.
// CGameData::TakeGoodFromPile (0x00505820): (pile): one reserved unit is
//   taken: leaving (+0x2) and amount (+0x1) -= 1. A storehouse pile (kind 0)
//   that is now empty with nothing coming becomes an empty pile
//   (MakePileEmpty) and gets back the goods type of its storehouse
//   (PileNeighbourBuildingByteE, SetPileGood; not if that is 0xff); an
//   empty dropped pile (kind 0xfe) is removed from its tile
//   (RemovePileFromTile). EAX = the last callee's, else world + pile * 14
//   (callers use AL at most). ret 4.
// CGameData::StealGoodFromPile (0x00505c20): (pile): a thief takes one unit
//   (PileIncAmountLeaving, TakeGoodFromPile). Nothing on the pile: AL = 0.
//   Per kind, when no unit is free (amount - leaving <= 0): storehouse
//   kinds (0..0x32) and output piles cancel the first settler fetching
//   from the pile's tile (jobs CarrierWalkToPile, CarrierAtPile,
//   CarrierPickUp, 76, 77, CarrierWalkToTool, CarrierTakeTool; with nothing
//   leaving: AL = 1 for kinds 0..0x32, 0 for output piles, and nothing is
//   taken); trade ring piles (only the low nibble of leaving counts) cancel
//   the first donkey with job 307/308 there, or take back his second unit
//   (PileDecAmountLeaving); order piles refuse (DebugLog "OrderPile nix mehr
//   frei!", AL = 0); dropped piles cancel a fetcher if units are leaving.
//   Kinds 0x33..0xfb: AL = 1, nothing happens. ret 4.
// All thiscall (ECX = world).

#include "game/debug_log.h"
#include "game/enums/goods.h"
#include "game/enums/piles.h"
#include "game/enums/job_ids.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/world.h"
#include "hooks.h"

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

// The tile a pile lies on (32-bit arithmetic of the original).
Tile& PileTile(CGameData* world, const Pile& pile) {
    return TileAtOffset(world, TileOffset(pile.x, pile.y));
}

// Puts `pile` at the head of the list whose head word is `head` (next, the
// old head's previous, previous, head: the original's order).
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

using SetPileGoodFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t pile, std::uint32_t good);
using DropGoodNearFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t good,
                                                  std::uint32_t amount, std::uint32_t x, std::uint32_t y);

// Purpose: An empty pile slot (e.g. a building's output place) gets a goods type again: it moves from
// its area's list of empty piles to the list of piles of that goods type, where carriers look.
void __fastcall CGameData_SetPileGood(CGameData* world, void*, std::uint32_t pile, std::uint32_t good) {
    Pile& p = world->piles[pile];
    const std::uint32_t area = PileTile(world, p).area;
    Area& record = world->areas[area];
    // Leave the empty list (a pile without a previous link is taken to be
    // its head, whatever its goods type).
    if (p.prev != 0) {
        world->piles[p.prev].next = p.next;
    } else {
        record.pile_list = p.next;
    }
    if (p.next != 0) {
        world->piles[p.next].prev = p.prev;
    }
    p.good = Truncated<Good>(good);
    // The original reads the head through the argument's low byte and writes
    // it through the stored goods byte (the same index).
    const std::uint16_t head = record.piles_by_goods[good & 0xff];
    p.next = head;
    if (head != 0) {
        world->piles[head].prev = static_cast<std::uint16_t>(pile);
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
        CGameData_AddPlayerCounter(world, nullptr, PileTile(world, p).owner, good, remaining);
        return 0;
    }
    CGameData_AddPlayerCounter(world, nullptr, PileTile(world, p).owner, good, kPileFull - had);
    const std::uint32_t now = p.amount;  // read again after the call, as the original
    p.amount = kPileFull;
    return remaining + now - kPileFull;
}

// 0x5046b0, part (2): whether a new dropped pile may go on the tile at
// (nx, ny): on the map, free of flags 0x0f, settlers, piles and buildings,
// with a walk region, and no pile or building on its six neighbours.
bool CanPlaceNewPile(CGameData* world, std::uint32_t nx, std::uint32_t ny) {
    if (CGameData_IsOnMap(world, nullptr, nx, ny) == 0) {
        return false;
    }
    const std::uint32_t at = TileOffset(nx, ny);
    const Tile& tile = TileAtOffset(world, at);
    if ((tile.flags & kTileFlagsNoNewPile) != 0 || tile.settler != 0 || tile.walk_region == 0 ||
        tile.object_number != 0) {
        return false;
    }
    static constexpr std::uint32_t kNeighbours[] = {kTileRowBytes, 0u - kTileRowBytes, kTileBytes, 0u - kTileBytes,
                                                    kTileRowBytes + kTileBytes, 0u - kTileRowBytes - kTileBytes};
    for (const std::uint32_t step : kNeighbours) {
        if (TileAtOffset(world, at + step).object_number != 0) {
            return false;
        }
    }
    return true;
}

}  // namespace

// Purpose: Puts goods on the ground near a place (e.g. what a settler carried when it lost its job, or
// what is left of a destroyed building): first onto nearby dropped piles of the same goods, then as new
// piles on free tiles further out.
void __fastcall CGameData_DropGoodNear(CGameData* world, void*, std::uint32_t good, std::uint32_t amount,
                                                std::uint32_t x, std::uint32_t y) {
    std::uint32_t remaining = amount;
    for (std::uint32_t i = 0; remaining != 0 && i < kOffsetEntries; ++i) {
        const MapOffset& offset = world->offsets[i];
        const std::uint32_t tx = static_cast<std::uint32_t>(offset.dx) + x;
        const std::uint32_t ty = static_cast<std::uint32_t>(offset.dy) + y;
        if (CGameData_IsOnMap(world, nullptr, tx, ty) != 0) {
            remaining = AddToDroppedPile(world, good, remaining, tx, ty);
        }
        // New piles trail the search by 37 entries, so nearby piles are
        // filled first.
        if (remaining == 0 || i < kNewPileLag) {
            continue;
        }
        const MapOffset& back = world->offsets[i - kNewPileLag];
        const std::uint32_t nx = static_cast<std::uint32_t>(back.dx) + x;
        const std::uint32_t ny = static_cast<std::uint32_t>(back.dy) + y;
        if (!CanPlaceNewPile(world, nx, ny)) {
            continue;
        }
        const std::uint32_t created =
            CGameData_CreatePile(world, nullptr, nx, ny, good, remaining, Value(PileKind::Dropped));
        CGameData_AddPlayerCounter(world, nullptr, PileTile(world, world->piles[created]).owner, good, remaining);
        remaining = 0;
    }
}

std::uint32_t __fastcall CGameData_PileNeighbourBuildingByteE(CGameData* world, void* edx, std::uint32_t pile);
void __fastcall CGameData_MakePileEmpty(CGameData* world, void* edx, std::uint32_t pile);
void __fastcall CGameData_RemovePileFromTile(CGameData* world, void* edx, std::uint32_t pile);

// Purpose: A settler takes one unit from a pile it had reserved: the pile shrinks; an empty storehouse
// pile is kept (and gets its storehouse's goods type back), an empty pile on the ground goes away.
void __fastcall CGameData_TakeGoodFromPile(CGameData* world, void*, std::uint32_t pile) {
    Pile& p = world->piles[pile];
    p.leaving = static_cast<std::uint8_t>(p.leaving - 1);
    p.amount = static_cast<std::uint8_t>(p.amount - 1);
    if (p.art == PileKind::Storehouse) {
        if (p.amount != 0 || p.coming != 0) {
            return;
        }
        const std::uint32_t goods = CGameData_PileNeighbourBuildingByteE(world, nullptr, pile);
        // The original keeps the goods byte in the low byte of its argument slot.
        const std::uint32_t argument = (pile & 0xffffff00u) | (goods & 0xff);
        if ((goods & 0xff) == Value(Good::Empty)) {
            CGameData_MakePileEmpty(world, nullptr, pile);
            return;
        }
        CGameData_MakePileEmpty(world, nullptr, pile);
        CGameData_SetPileGood(world, nullptr, pile, argument);
        return;
    }
    if (p.amount != 0 || p.art != PileKind::Dropped) {
        return;
    }
    CGameData_RemovePileFromTile(world, nullptr, pile);
}

void __fastcall CGameData_ResetSettlerToIdle(CGameData* world, void* edx, std::uint32_t settler);
void __fastcall CGameData_PileDecAmountLeaving(CGameData* world, void* edx, std::uint32_t pile);

namespace {

// The jobs of a settler on its way to fetch from a pile (or at it).
bool IsFetchJob(Job job) {
    return job == Job::CarrierWalkToPile || job == Job::CarrierAtPile || job == Job::CarrierPickUp ||
           job == Job::CarrierWalkToSourcePile || job == Job::CarrierAtSourcePile ||
           job == Job::CarrierWalkToTool || job == Job::CarrierTakeTool;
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
            CGameData_ResetSettlerToIdle(world, nullptr, s);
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
                CGameData_ResetSettlerToIdle(world, nullptr, s);
            } else {
                settler.second_unit = 0;
                CGameData_PileDecAmountLeaving(world, nullptr, pile);
            }
            return;
        }
    }
}

}  // namespace

// Purpose: A thief takes one unit from a pile. If every unit is already promised to a carrier, the
// first carrier on its way there is sent back idle; a building's order pile that is fully promised
// can't be robbed. Returns whether the theft worked (AL).
std::uint32_t __fastcall CGameData_StealGoodFromPile(CGameData* world, void*, std::uint32_t pile) {
    Pile& p = world->piles[pile];
    if (p.amount == 0) {
        return (pile * 7u) & 0xffffff00u;  // the original's EAX: AL = 0
    }
    const std::int32_t free = static_cast<std::int32_t>(p.amount) - static_cast<std::int32_t>(p.leaving);
    const PileKind kind = p.art;
    if (Value(p.art) <= kLastStoragePileKind || kind == PileKind::Output) {
        if (free <= 0) {
            if (p.leaving == 0) {
                return kind == PileKind::Output ? 0 : 1;
            }
            CancelFirstFetcher(world, p);
        }
    } else if (kind == PileKind::TradeRing) {
        const std::uint32_t leaving = p.leaving & kTradeRingLeavingMask;
        if (static_cast<std::int32_t>(p.amount) - static_cast<std::int32_t>(leaving) <= 0) {
            if (leaving == 0) {
                return 0;
            }
            CancelFirstTradeRingFetcher(world, pile);
        }
    } else if (kind == PileKind::Order) {
        if (free <= 0) {
            GameDebugLog(texts::kOrderPileFull);
            return 0;
        }
    } else if (kind == PileKind::Dropped) {
        if (free <= 0 && p.leaving != 0) {
            CancelFirstFetcher(world, p);
        }
    } else {
        return 1;  // kinds 51..251 (0x33..0xfb): nothing happens
    }
    CGameData_PileIncAmountLeaving(world, nullptr, pile);
    CGameData_TakeGoodFromPile(world, nullptr, pile);
    return 1;
}

using PileFn = decltype(&CGameData_StealGoodFromPile);
S3RE_HOOK(0x00505c20, CGameData_StealGoodFromPile, PileFn, Original_CGameData_StealGoodFromPile,
          CGameData_StealGoodFromPile);
S3RE_HOOK(0x00505820, CGameData_TakeGoodFromPile, decltype(&CGameData_TakeGoodFromPile), Original_CGameData_TakeGoodFromPile,
          CGameData_TakeGoodFromPile);
S3RE_HOOK(0x005061b0, CGameData_SetPileGood, decltype(&CGameData_SetPileGood), Original_CGameData_SetPileGood, CGameData_SetPileGood);
S3RE_HOOK(0x005046b0, CGameData_DropGoodNear, decltype(&CGameData_DropGoodNear), Original_CGameData_DropGoodNear, CGameData_DropGoodNear);

}  // namespace s3re::game

// Goods piles in the per-area, per-goods-type lists.
//
// A tile's object_number is a building's number when kTileHasBuilding is set, otherwise the number of the goods pile lying
// there (0 = none). Areas keep a doubly linked list of piles per goods type and one of empty piles. Output piles and dropped
// piles leave their goods list while every unit on them is spoken for (amount == leaving) and come back when one is free
// again (PileIncAmountLeaving / PileDecAmountLeaving, AddGoodsToPile).

#include "game/debug_log.h"
#include "game/enums/goods.h"
#include "game/enums/piles.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <vector>

namespace s3re::game {

using layout::Building;
using layout::kTileHasBuilding;
using layout::Pile;
using layout::Tile;

namespace {

constexpr std::uint8_t kPileCapacity = 8;  // more than this on one pile is logged as an error

// The tile a pile lies on (its x/y words, so always a real tile index).
Tile& TileOf(CGameData* world, const Pile& pile) { return world->tiles[pile.x][pile.y]; }

// Output and dropped piles are the ones that leave their goods list while
// every unit on them is spoken for.
bool LeavesListWhenReserved(const Pile& pile) { return pile.art == PileKind::Output || pile.art == PileKind::Dropped; }

// Puts `pile` at the head of the list whose head word is `head`, in the
// original's order of writes (next, the old head's previous, previous, head).
void PushFront(CGameData* world, std::uint32_t pile, std::uint16_t& head) {
    Pile& p = world->piles[pile];
    const std::uint32_t next = head;
    p.next = static_cast<std::uint16_t>(next);
    if (next != 0) {
        world->piles[next].prev = static_cast<std::uint16_t>(pile);
    }
    p.prev = 0;
    head = static_cast<std::uint16_t>(pile);
}

}  // namespace

// 0x5051b0: A goods pile lying on a tile becomes part of the economy: its goods count towards the tile owner's stock
// and the pile is listed in its area, so carriers can find it.
void CGameData::AddTilePileToArea(std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAtOffset(this, TileOffset(x, y));
    const std::uint32_t pile = tile.object_number;
    if (pile == 0 || (tile.flags & kTileHasBuilding) != 0) {
        return;
    }
    const std::uint32_t area = tile.area;
    DebugLog(texts::kPileTaken, pile, area);
    const Pile& p = piles[pile];
    AddPlayerCounter(tile.owner, Value(p.good), p.amount);
    // The original reads the goods byte again for the head's second access;
    // nothing in between can change it, so one reference serves both.
    PushFront(this, pile, areas[area].piles_by_goods[Value(p.good)]);
}

S3RE_METHOD(0x005051b0, CGameData::AddTilePileToArea);

// 0x505650: One more unit of goods arrives on a pile. If the pile has become available for collection, it is listed in
// its area so carriers can find it.
void CGameData::AddGoodsToPile(std::uint32_t pile) {
    Pile& p = piles[pile];
    auto log = [&](std::uint32_t kind) {
        DebugLog(texts::kPileDetails, pile, kind, static_cast<std::uint32_t>(p.good), static_cast<std::uint32_t>(p.x),
                 static_cast<std::uint32_t>(p.y));
    };
    if (p.art == PileKind::Storehouse && p.coming == 0) {
        log(Value(PileKind::Storehouse));
    }
    if (p.art == PileKind::Dropped) {
        log(Value(PileKind::Dropped));
    }
    if (p.art == PileKind::Output) {
        if (p.amount == p.leaving) {
            // Everything was spoken for, so the pile was out of its list:
            // with the new unit it is listed again.
            const std::uint32_t area = TileOf(this, p).area;
            PushFront(this, pile, areas[area].piles_by_goods[Value(p.good)]);
        }
    }
    p.coming = static_cast<std::uint8_t>(p.coming - 1);
    p.amount = static_cast<std::uint8_t>(p.amount + 1);
    if (p.amount > kPileCapacity) {
        log(Value(p.art));
    }
}

S3RE_METHOD(0x00505650, CGameData::AddGoodsToPile);

namespace {

// 0x5058c0..: PileIncAmountLeaving's error report when a pile already has
// a full pile's worth of units leaving: the pile, and the first building
// that refers to it.
void LogOverfullLeaving(CGameData* world, std::uint32_t pile) {
    const Pile& p = world->piles[pile];
    DebugLog(texts::kPileIncAmountLeaving, static_cast<std::uint32_t>(p.art), pile,
             static_cast<std::uint32_t>(p.amount), static_cast<std::uint32_t>(p.good),
             static_cast<std::uint32_t>(p.leaving), static_cast<std::uint32_t>(p.x), static_cast<std::uint32_t>(p.y));
    const std::uint32_t count = world->building_high_water;
    if (count < 1) {
        return;
    }
    // (The index is kept in 16 bits.)
    std::uint32_t i = 1;
    for (;;) {
        const Building& building = world->buildings[i];
        if (building.piles[0] == pile || building.piles[1] == pile || building.piles[2] == pile ||
            building.pile_ring == pile) {
            const Building& found = world->buildings[i & 0xffffu];
            DebugLog(texts::kPileIncAmountLeavingBuilding, static_cast<std::uint32_t>(found.art),
                     static_cast<std::uint32_t>(found.buildup));
            return;
        }
        ++i;
        if ((i & 0xffffu) > count) {
            return;
        }
    }
}

}  // namespace

// 0x5058c0: A carrier is coming to take one unit from a pile. Once every unit on the pile is spoken for, the pile is
// taken out of its area's list, so no other carrier is sent for it.
void CGameData::PileIncAmountLeaving(std::uint32_t pile) {
    Pile& p = piles[pile];
    if (p.leaving >= kPileCapacity) {
        LogOverfullLeaving(this, pile);
    }
    p.leaving = static_cast<std::uint8_t>(p.leaving + 1);
    if (p.amount != p.leaving) {
        return;
    }
    if (!LeavesListWhenReserved(p)) {
        return;
    }
    // Every unit is spoken for: unlink the pile from its goods list (its
    // own links stay).
    const std::uint32_t area = TileOf(this, p).area;
    const std::uint32_t previous = p.prev;
    const std::uint32_t next = p.next;
    if (previous != 0) {
        piles[previous].next = static_cast<std::uint16_t>(next);
    } else {
        areas[area].piles_by_goods[Value(p.good)] = static_cast<std::uint16_t>(next);
    }
    if (next != 0) {
        piles[next].prev = static_cast<std::uint16_t>(previous);
    }
}

S3RE_METHOD(0x005058c0, CGameData::PileIncAmountLeaving);

// 0x505bc0: One more unit of goods is on its way to a pile (counted in byte +0x3).
void CGameData::PileIncAmountComing(std::uint32_t pile) {
    std::uint8_t& coming = piles[pile].coming;
    coming = static_cast<std::uint8_t>(coming + 1);
}

// 0x505bf0: One unit less is on its way to a pile (probably when a delivery is cancelled).
void CGameData::PileDecAmountComing(std::uint32_t pile) {
    std::uint8_t& coming = piles[pile].coming;
    coming = static_cast<std::uint8_t>(coming - 1);
}

// 0x504650: Removes a goods pile from the map: its tile no longer holds it and the record's goods byte is cleared
// (probably freeing the record).
void CGameData::RemovePileFromTile(std::uint32_t pile) {
    TileOf(this, piles[pile]).object_number = 0;
    piles[pile].good = Good::Nothing;  // a free pile record
}

S3RE_METHOD(0x00505bc0, CGameData::PileIncAmountComing);
S3RE_METHOD(0x00505bf0, CGameData::PileDecAmountComing);
S3RE_METHOD(0x00504650, CGameData::RemovePileFromTile);

// 0x505ac0: A carrier that was to take a unit from a pile won't (or has taken it): one unit less is leaving. If the
// pile had been taken out of its area's list because everything on it was spoken for, it is listed again, so carriers
// can be sent for it.
void CGameData::PileDecAmountLeaving(std::uint32_t pile) {
    Pile& p = piles[pile];

    if (p.amount == p.leaving && LeavesListWhenReserved(p)) {
        const std::uint32_t area = TileOf(this, p).area;
        PushFront(this, pile, areas[area].piles_by_goods[Value(p.good)]);
    }
    p.leaving = static_cast<std::uint8_t>(p.leaving - 1);
}

// 0x506080: A pile has no goods left (probably a building's pile slot that was emptied): it leaves its area's list for
// its goods type and is kept, marked empty, in the area's list of empty piles.
void CGameData::MakePileEmpty(std::uint32_t pile) {
    Pile& p = piles[pile];
    const std::uint32_t area = TileOf(this, p).area;
    // Unlink from the goods list.
    const std::uint32_t previous = p.prev;
    if (previous != 0) {
        piles[previous].next = p.next;
    } else {
        areas[area].piles_by_goods[Value(p.good)] = p.next;
    }
    const std::uint32_t next = p.next;
    if (next != 0) {
        piles[next].prev = p.prev;
    }
    // Push onto the empty list.
    std::uint16_t& head = areas[area].pile_list;
    p.next = head;
    if (head != 0) {
        piles[head].prev = static_cast<std::uint16_t>(pile);
    }
    p.prev = 0;
    p.good = Good::Empty;
    head = static_cast<std::uint16_t>(pile);
}

S3RE_METHOD(0x00505ac0, CGameData::PileDecAmountLeaving);
S3RE_METHOD(0x00506080, CGameData::MakePileEmpty);

S3RE_METHOD(0x00504420, CGameData::CreatePile);

namespace {

// Pile records 1..31998 can be used; reaching 31999 (0x7cff) means none is free.
constexpr std::uint32_t kPileLimit = 31999;

// Puts `pile` at the head of the list whose head word is `head` (CreatePile's
// order of writes: the head before the previous link).
void LinkAtHead(CGameData* world, std::uint32_t pile, std::uint16_t& head) {
    const std::uint16_t first = head;
    world->piles[pile].next = first;
    if (first != 0) {
        world->piles[first].prev = static_cast<std::uint16_t>(pile);
    }
    head = static_cast<std::uint16_t>(pile);
    world->piles[pile].prev = 0;
}

// CreatePile's kinds (a full dword, compared as such).
bool IsStorageKind(std::uint32_t kind) { return kind <= kLastStoragePileKind; }

}  // namespace

// 0x504420: Puts a new goods pile on a tile (probably when goods are dropped or produced) and adds it to its area's
// pile list for its goods type.
std::uint32_t CGameData::CreatePile(std::uint32_t x, std::uint32_t y, std::uint32_t goods, std::uint32_t amount,
                                    std::uint32_t kind) {
    std::uint32_t pile = 1;
    while (piles[pile].good != Good::Nothing && pile != kPileLimit) {
        ++pile;
    }
    if (pile == kPileLimit) {
        return 0;
    }
    if (pile > pile_high_water) {
        pile_high_water = pile;
    }
    Pile& record = piles[pile];
    record.good = Truncated<Good>(goods);
    record.amount = static_cast<std::uint8_t>(amount);
    record.leaving = 0;
    record.coming = 0;
    record.art = Truncated<PileKind>(kind);
    record.x = static_cast<std::uint16_t>(x);
    record.y = static_cast<std::uint16_t>(y);
    Tile& tile = TileAtOffset(this, TileOffset(x, y));
    tile.object_number = static_cast<std::uint16_t>(pile);
    const std::uint32_t area = tile.area;
    // An empty pile's goods (0xff) have no list, so it is only looked up where it is used.
    const auto goodsHead = [&]() -> std::uint16_t& { return areas[area].piles_by_goods[goods]; };
    if (amount == 0) {
        if (IsStorageKind(kind)) {
            if (goods != Value(Good::Empty)) {
                LinkAtHead(this, pile, goodsHead());
            } else {
                LinkAtHead(this, pile, areas[area].pile_list);
            }
            return pile;
        }
    } else if (IsStorageKind(kind) || kind == Value(PileKind::Dropped) || kind == Value(PileKind::Output)) {
        // Piles in water or in area 0 get no links.
        if (area != 0 && area < layout::kTileAreaWater) {
            LinkAtHead(this, pile, goodsHead());
        } else {
            record.next = 0;
            record.prev = 0;
        }
        return pile;
    }
    record.next = 0;
    record.prev = 0;
    return pile;
}

}  // namespace s3re::game

// Goods piles in the per-area, per-goods-type lists.
//
// A tile's uint16 +0x2 is a building number when flag 0x20 of byte +0xa is
// set, otherwise the number of the goods pile lying there (0 = none). Area
// records (0x2e0 bytes at world+0xe145e8; +0x0 player) keep a doubly linked
// list of piles per goods type: uint16 heads at +0xa + type*2. Piles
// (14-byte records at world+0x123885c; +0x0 goods type, +0x1 amount, +0x4
// kind, PileKind in enums.h) link with +0xa (previous) and +0xc (next).
// Output piles (0xff) and dropped piles (0xfe) leave their goods list while
// every unit on them is spoken for (amount == leaving) and come back when
// one is free again (PileIncAmountLeaving / PileDecAmountLeaving,
// AddGoodsToPile).
//
// CGameData::AddTilePileToArea (0x005051b0): (x, y): if the tile holds a
//   pile (word +0x2 != 0 and no building flag): DebugLog("Pile %u Taken ,
//   eco %u", pile, area), adds the pile's amount to the goods counter of
//   the tile owner (CGameData::AddPlayerCounter(owner, type, amount)), and
//   puts the pile at the head of its area's list for its goods type (area =
//   the tile's area word +0x14, used as is). EAX (the only caller
//   tail-returns it) reproduced: world + tile index * 24 when there is no
//   pile, else area * 0x170. ret 8.
// CGameData::AddGoodsToPile (0x00505650): (pile): one more unit on the
//   pile: byte +0x3 (units on the way) -= 1, amount (+0x1) += 1. Before
//   that, an output pile (kind 0xff) whose amount equals its reserved count
//   (+0x2) is put at the head of its area's list for its goods type (as in
//   AddTilePileToArea; area = the area word of the pile's tile +0x6/+0x8).
//   DebugLog("...", pile, kind, goods, x, y) (format at 0x6a6150) for kind 0
//   with byte +0x3 == 0, for kind 0xfe, and when the amount reaches 9 or
//   more. EAX (callers ignore it; one tail-returns it) reproduced from the
//   original's register use. ret 4.
// CGameData::PileIncAmountLeaving (0x005058c0) (name from its DebugLog
//   text): (pile): one more unit is to leave the pile: byte +0x2 (units
//   leaving) += 1. If it was 8 or more before: DebugLog("PileIncAmountLeaving:
//   art ...", kind, pile, amount, goods, leaving, x, y) and, for the first
//   building 1..count (count at world+0x1499e60; 0x3a-byte records at
//   world+0x1499e64) with one of its words +0x10/+0x12/+0x14/+0xe equal to
//   the pile, DebugLog("... Building[i].art ...", type +0x6, buildup +0x21).
//   (The loop index is compared with the count in 16 bits, as in the
//   original.) Then, if all units are leaving (amount +0x1 == leaving) and
//   the kind (+0x4) is 0xff or 0xfe, the pile is unlinked from its area's
//   list for its goods type (area = the area word of the pile's tile); its
//   own links stay. EAX (callers ignore it or tail-return it; some only
//   overwrite AL) reproduced. ret 4.
// CGameData::PileIncAmountComing (0x00505bc0) / PileDecAmountComing
//   (0x00505bf0): (pile): byte +0x3 (units on the way) += 1 / -= 1. EAX =
//   the byte's address. ret 4.
// CGameData::RemovePileFromTile (0x00504650): (pile): the pile word +0x2 of
//   the tile at (+0x6, +0x8) = 0 and the goods byte +0x0 = 0. EAX = pile +
//   0x14d2e2 (the original's index arithmetic). ret 4.
// CGameData::PileDecAmountLeaving (0x00505ac0): (pile): the counterpart of
//   PileIncAmountLeaving: byte +0x2 (units leaving) -= 1. Before that, if
//   all units were leaving (amount +0x1 == leaving) and the kind (+0x4) is
//   0xff or 0xfe, the pile goes back to the head of its area's list for its
//   goods type (area = the area word of the pile's tile). EAX (callers only
//   overwrite AX) reproduced: the new leaving byte in AL, the upper bits of
//   area * 0x170 after a relink, else of pile * 7. ret 4.
// CGameData::MakePileEmpty (0x00506080): (pile): the pile leaves its area's
//   list for its goods type (unlinked as in PileIncAmountLeaving), its goods
//   byte becomes 0xff (Good::Empty, an allocated pile without goods) and it
//   goes to the head of the area's list +0x8 (empty piles). EAX = pile +
//   0x14d2e2. ret 4.
// CGameData::CreatePile (0x00504420): (x, y, goods, amount, kind): takes the
//   first free pile record 1..0x7cfe (goods byte 0; record 0x7cff counts as
//   "none free": EAX = 0 then, nothing changes), raises the high-water mark
//   (dword world+0x1238858) if needed, fills goods, amount, kind, x, y with
//   leaving/coming 0, and puts the pile number into the tile's word +0x2.
//   Then it links the pile: with amount 0 and kind <= 0x32 at the head of
//   its area's list for its goods type (the empty-pile list +0x8 for goods
//   0xff); with amount != 0 and kind <= 0x32, 0xfe or 0xff at the head of
//   the goods list, unless the tile's area word is 0 or >= 0x8000 (then no
//   links); other kinds get no links (previous and next 0). Goods, amount
//   and kind are compared as full dwords, the goods index too. EAX = the
//   pile (callers keep AX). ret 0x14.
// thiscall (ECX = world).

#include "game/debug_log.h"
#include "game/enums/goods.h"
#include "game/enums/piles.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/world.h"
#include "hooks.h"

#include <cstdint>
#include <vector>

namespace s3re::game {

using layout::Area;
using layout::Building;
using layout::Pile;
using layout::Tile;
using layout::kTileHasBuilding;

namespace {

// The original computes the area's list head as (area * 0x170 + goods) * 2
// bytes into the area table, and returns area * 0x170 in EAX.

// RemovePileFromTile and MakePileEmpty return pile + 0x14d2e2: the pile
// table's offset in records (the original's index arithmetic).
static_assert(sizeof(void*) != 4 || offsetof(CGameData, piles) % sizeof(Pile) == 0);

constexpr std::uint8_t kPileCapacity = 8;  // more than this on one pile is logged as an error

// The tile a pile lies on (its x/y words, so always a real tile index).
Tile& TileOf(CGameData* world, const Pile& pile) {
    return world->tiles[pile.x][pile.y];
}

// Output and dropped piles are the ones that leave their goods list while
// every unit on them is spoken for.
bool LeavesListWhenReserved(const Pile& pile) {
    return pile.art == PileKind::Output || pile.art == PileKind::Dropped;
}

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

// Purpose: A goods pile lying on a tile becomes part of the economy: its goods count towards the tile
// owner's stock and the pile is listed in its area, so carriers can find it.
void __fastcall CGameData_AddTilePileToArea(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    // x, y are full dwords: the tile offset is computed in 32 bits as in the original.
    Tile& tile = TileAtOffset(world, TileOffset(x, y));
    const std::uint32_t pile = tile.object_number;
    if (pile == 0 || (tile.flags & kTileHasBuilding) != 0) {
        return;
    }
    const std::uint32_t area = tile.area;
    GameDebugLog(texts::kPileTaken, pile, area);
    const Pile& p = world->piles[pile];
    CGameData_AddPlayerCounter(world, nullptr, tile.owner, Value(p.good), p.amount);
    // The original reads the goods byte again for the head's second access;
    // nothing in between can change it, so one reference serves both.
    PushFront(world, pile, world->areas[area].piles_by_goods[Value(p.good)]);
}

S3RE_HOOK(0x005051b0, CGameData_AddTilePileToArea, decltype(&CGameData_AddTilePileToArea), Original_CGameData_AddTilePileToArea,
          CGameData_AddTilePileToArea);

// Purpose: One more unit of goods arrives on a pile. If the pile has become available for collection, it is
// listed in its area so carriers can find it.
void __fastcall CGameData_AddGoodsToPile(CGameData* world, void*, std::uint32_t pile) {
    Pile& p = world->piles[pile];
    auto log = [&](std::uint32_t kind) {
        GameDebugLog(texts::kPileDetails, pile, kind, static_cast<std::uint32_t>(p.good), static_cast<std::uint32_t>(p.x),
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
            const std::uint32_t area = TileOf(world, p).area;
            PushFront(world, pile, world->areas[area].piles_by_goods[Value(p.good)]);
        }
    }
    p.coming = static_cast<std::uint8_t>(p.coming - 1);
    p.amount = static_cast<std::uint8_t>(p.amount + 1);
    if (p.amount > kPileCapacity) {
        log(Value(p.art));
    }
}

S3RE_HOOK(0x00505650, CGameData_AddGoodsToPile, decltype(&CGameData_AddGoodsToPile), Original_CGameData_AddGoodsToPile, CGameData_AddGoodsToPile);

namespace {

// 0x5058c0..: PileIncAmountLeaving's error report when a pile already has
// a full pile's worth of units leaving: the pile, and the first building
// that refers to it.
void LogOverfullLeaving(CGameData* world, std::uint32_t pile) {
    const Pile& p = world->piles[pile];
    GameDebugLog(texts::kPileIncAmountLeaving, static_cast<std::uint32_t>(p.art), pile,
                 static_cast<std::uint32_t>(p.amount), static_cast<std::uint32_t>(p.good),
                 static_cast<std::uint32_t>(p.leaving), static_cast<std::uint32_t>(p.x),
                 static_cast<std::uint32_t>(p.y));
    const std::uint32_t count = world->building_high_water;
    if (count < 1) {
        return;
    }
    // The building index is kept in 16 bits (compared with the count after
    // `& 0xffff`), as in the original.
    std::uint32_t i = 1;
    for (;;) {
        const Building& building = world->buildings[i];
        if (building.piles[0] == pile || building.piles[1] == pile || building.piles[2] == pile ||
            building.pile_ring == pile) {
            const Building& found = world->buildings[i & 0xffffu];
            GameDebugLog(texts::kPileIncAmountLeavingBuilding, static_cast<std::uint32_t>(found.art),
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

// Purpose: A carrier is coming to take one unit from a pile. Once every unit on the pile is spoken for, the
// pile is taken out of its area's list, so no other carrier is sent for it.
void __fastcall CGameData_PileIncAmountLeaving(CGameData* world, void*, std::uint32_t pile) {
    Pile& p = world->piles[pile];
    if (p.leaving >= kPileCapacity) {
        LogOverfullLeaving(world, pile);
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
    const std::uint32_t area = TileOf(world, p).area;
    const std::uint32_t previous = p.prev;
    const std::uint32_t next = p.next;
    if (previous != 0) {
        world->piles[previous].next = static_cast<std::uint16_t>(next);
    } else {
        world->areas[area].piles_by_goods[Value(p.good)] = static_cast<std::uint16_t>(next);
    }
    if (next != 0) {
        world->piles[next].prev = static_cast<std::uint16_t>(previous);
    }
}

S3RE_HOOK(0x005058c0, CGameData_PileIncAmountLeaving, decltype(&CGameData_PileIncAmountLeaving), Original_CGameData_PileIncAmountLeaving,
          CGameData_PileIncAmountLeaving);

// Purpose: One more unit of goods is on its way to a pile (counted in byte +0x3).
void __fastcall CGameData_PileIncAmountComing(CGameData* world, void*, std::uint32_t pile) {
    std::uint8_t& coming = world->piles[pile].coming;
    coming = static_cast<std::uint8_t>(coming + 1);
}

// Purpose: One unit less is on its way to a pile (probably when a delivery is cancelled).
void __fastcall CGameData_PileDecAmountComing(CGameData* world, void*, std::uint32_t pile) {
    std::uint8_t& coming = world->piles[pile].coming;
    coming = static_cast<std::uint8_t>(coming - 1);
}

// Purpose: Removes a goods pile from the map: its tile no longer holds it and the record's goods byte is
// cleared (probably freeing the record).
void __fastcall CGameData_RemovePileFromTile(CGameData* world, void*, std::uint32_t pile) {
    TileOf(world, world->piles[pile]).object_number = 0;
    world->piles[pile].good = Good::Nothing;  // a free pile record
}

S3RE_HOOK(0x00505bc0, CGameData_PileIncAmountComing, decltype(&CGameData_PileIncAmountComing), Original_CGameData_PileIncAmountComing,
          CGameData_PileIncAmountComing);
S3RE_HOOK(0x00505bf0, CGameData_PileDecAmountComing, decltype(&CGameData_PileDecAmountComing), Original_CGameData_PileDecAmountComing,
          CGameData_PileDecAmountComing);
S3RE_HOOK(0x00504650, CGameData_RemovePileFromTile, decltype(&CGameData_RemovePileFromTile), Original_CGameData_RemovePileFromTile,
          CGameData_RemovePileFromTile);

// Purpose: A carrier that was to take a unit from a pile won't (or has taken it): one unit less is leaving.
// If the pile had been taken out of its area's list because everything on it was spoken for, it is listed
// again, so carriers can be sent for it.
void __fastcall CGameData_PileDecAmountLeaving(CGameData* world, void*, std::uint32_t pile) {
    Pile& p = world->piles[pile];

    if (p.amount == p.leaving && LeavesListWhenReserved(p)) {
        const std::uint32_t area = TileOf(world, p).area;
        PushFront(world, pile, world->areas[area].piles_by_goods[Value(p.good)]);
    }
    p.leaving = static_cast<std::uint8_t>(p.leaving - 1);
}

// Purpose: A pile has no goods left (probably a building's pile slot that was emptied): it leaves its
// area's list for its goods type and is kept, marked empty, in the area's list of empty piles.
void __fastcall CGameData_MakePileEmpty(CGameData* world, void*, std::uint32_t pile) {
    Pile& p = world->piles[pile];
    const std::uint32_t area = TileOf(world, p).area;
    // Unlink from the goods list; p.next is read again after the first
    // write, as in the original.
    const std::uint32_t previous = p.prev;
    if (previous != 0) {
        world->piles[previous].next = p.next;
    } else {
        world->areas[area].piles_by_goods[Value(p.good)] = p.next;
    }
    const std::uint32_t next = p.next;
    if (next != 0) {
        world->piles[next].prev = p.prev;
    }
    // Push onto the empty list; the original writes the goods byte between
    // the previous link and the head.
    std::uint16_t& head = world->areas[area].pile_list;
    p.next = head;
    if (head != 0) {
        world->piles[head].prev = static_cast<std::uint16_t>(pile);
    }
    p.prev = 0;
    p.good = Good::Empty;
    head = static_cast<std::uint16_t>(pile);
}

S3RE_HOOK(0x00505ac0, CGameData_PileDecAmountLeaving, decltype(&CGameData_PileDecAmountLeaving), Original_CGameData_PileDecAmountLeaving,
          CGameData_PileDecAmountLeaving);
S3RE_HOOK(0x00506080, CGameData_MakePileEmpty, decltype(&CGameData_MakePileEmpty), Original_CGameData_MakePileEmpty, CGameData_MakePileEmpty);

std::uint32_t __fastcall CGameData_CreatePile(CGameData* world, void* edx, std::uint32_t x, std::uint32_t y,
                                              std::uint32_t goods, std::uint32_t amount, std::uint32_t kind);

using CreatePileFn = decltype(&CGameData_CreatePile);
S3RE_HOOK(0x00504420, CGameData_CreatePile, CreatePileFn, Original_CGameData_CreatePile, CGameData_CreatePile);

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
bool IsStorageKind(std::uint32_t kind) {
    return kind <= kLastStoragePileKind;
}

}  // namespace

// Purpose: Puts a new goods pile on a tile (probably when goods are dropped
// or produced) and adds it to its area's pile list for its goods type.
std::uint32_t __fastcall CGameData_CreatePile(CGameData* world, void* /*edx*/, std::uint32_t x, std::uint32_t y,
                                              std::uint32_t goods, std::uint32_t amount, std::uint32_t kind) {
    std::uint32_t pile = 1;
    while (world->piles[pile].good != Good::Nothing && pile != kPileLimit) {
        ++pile;
    }
    if (pile == kPileLimit) {
        return 0;
    }
    if (pile > world->pile_high_water) {
        world->pile_high_water = pile;
    }
    Pile& record = world->piles[pile];
    record.good = Truncated<Good>(goods);
    record.amount = static_cast<std::uint8_t>(amount);
    record.leaving = 0;
    record.coming = 0;
    record.art = Truncated<PileKind>(kind);
    record.x = static_cast<std::uint16_t>(x);
    record.y = static_cast<std::uint16_t>(y);
    // x, y are full dwords: the tile offset is computed in 32 bits as in the original.
    Tile& tile = TileAtOffset(world, TileOffset(x, y));
    tile.object_number = static_cast<std::uint16_t>(pile);
    const std::uint32_t area = tile.area;
    // The goods index is the full dword argument (the 32-bit address
    // arithmetic of the indexing matches the original's). An empty pile's goods
    // (0xff) have no list, so it is only looked up where it is used.
    const auto goodsHead = [&]() -> std::uint16_t& { return world->areas[area].piles_by_goods[goods]; };
    if (amount == 0) {
        if (IsStorageKind(kind)) {
            if (goods != Value(Good::Empty)) {
                LinkAtHead(world, pile, goodsHead());
            } else {
                // Same links; the original clears the previous link before
                // writing the head here (different words, same result).
                LinkAtHead(world, pile, world->areas[area].pile_list);
            }
            return pile;
        }
    } else if (IsStorageKind(kind) || kind == Value(PileKind::Dropped) || kind == Value(PileKind::Output)) {
        // Piles in water or in area 0 get no links.
        if (area != 0 && area < layout::kTileAreaWater) {
            LinkAtHead(world, pile, goodsHead());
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

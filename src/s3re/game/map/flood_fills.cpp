// Flood fills over the map that use the tile ring (world+0xdfdc48, 10,000
// (uint16 x, uint16 y) entries; read index +0xe07888, write index
// +0xe0788c) as their queue, and a step that moves a tile between areas.
//
// Each fill puts the start tile into ring slot 0 (read = 0, write = 1),
// then repeatedly takes the tile at the read index and offers its six
// neighbours to a step function, which pushes the ones it accepts at the
// write index. The six neighbours, in this order: (x-1, y) if x != 0,
// (x+1, y) if x != mapSize-1, (x, y-1) if y != 0, (x, y+1) if y !=
// mapSize-1, (x-1, y-1) if x != 0 and y != 0, (x+1, y+1) if x != mapSize-1
// and y != mapSize-1. The read index wraps from 10,000 to 0; the ring is
// never checked for overflow (a frontier of 10,000 tiles would overwrite
// unread entries, in the original as here).
//
// CGameData::FloodFillTileWord16 (0x0051c6c0): (x, y, value). The uint16 at
//   tile +0x16 of the start tile is `old`; the start tile is set to `value`
//   (low word) and every connected tile whose word equals `old` too (step
//   CGameData::ReplaceTileWord16AndQueue, which compares the zero-extended
//   word with `old` and stores the low word of `value`). Loops for ever if
//   the low word of `value` equals `old`, as the original does. x and y are
//   used at full 32 bits for the start tile, and stored as uint16 in the
//   ring. EAX = the final read index (callers 0x51c545 tail-return it).
//   ret 0xc.
// CGameData::FloodFillTileByte10 (0x0051c8a0): the same for the byte at
//   tile +0x10 (step CGameData::ReplaceTileByte10AndQueue). ret 0xc.
// CGameData::FloodMarkAreaTerrain5To7 (0x0051cee0): (x, y, value). Marks
//   the start tile and every connected tile flagged 0x10 (tile +0xa) whose
//   terrain (+0x6) is 5..7 and flag 0x80 clear with area word value +
//   0x8000 (CGameData::SetTileAreaMarked); the step
//   CGameData::QueueMarkedTileTerrain5To7 clears the 0x10 flag of every tile
//   it queues, so each tile is queued once. A do-while: the start tile is
//   processed without a check. EAX = write index (callers ignore it).
//   ret 0xc.
// CGameData::FloodSetByte10MarkedTiles (0x0051d450): (x, y, value). Like
//   FloodMarkAreaTerrain5To7, but sets the tile byte +0x10 to `value` (low
//   byte) and spreads over tiles flagged 0x10 without flag 0x01
//   (CGameData::QueueMarkedTileNoOwner). EAX = write index (ignored).
//   ret 0xc.
// CGameData::FloodSetWord16RoomyTiles (0x0051d2b0, batch 27): (x, y,
//   value). Like FloodSetByte10MarkedTiles, but sets the word +0x16 to
//   `value` (low word) and spreads with CGameData_QueueMarkedTileWithRoom
//   (logic_helpers.cpp: marked 0x10, and no blocked tile or terrain class
//   0x2_ within two steps). EAX = write index (ignored). ret 0xc. Called by
//   the area set-up 0x51a580.
// CGameData::MoveTileToAreaAndQueue (0x004e6430): (x, y, oldArea, newArea):
//   if the tile's area word (tile +0x14) equals oldArea (zero-extended,
//   32-bit compare): CGameData::RemoveTileFromArea(x, y),
//   CGameData::AssignTileToArea(x, y, newArea), and push (x, y) at the
//   write index. A step of the area flood fills (callers 0x4e6150 and
//   others). EAX (ignored by callers) reproduced: oldArea if the area
//   differed, else the incremented write index before it wraps. ret 0x10.
// CGameData::FloodMoveArea (0x004e62c0): (x, y, newArea): the start tile's
//   area word is `old`; puts the start tile in the ring, moves it to newArea
//   (RemoveTileFromArea, AssignTileToArea) and floods with the step
//   CGameData::MoveTileToAreaAndQueue(neighbour, old, newArea). Loops for
//   ever if newArea == old. EAX = the final read index (ignored). ret 0xc.
// CGameData::FloodAssignMarkedTiles (0x004e6cd0): (x, y, area, player):
//   puts the start tile in the ring; each tile taken from the ring leaves
//   its area (RemoveTileFromArea), joins `area` (AssignTileToArea) and
//   queues its neighbours with CGameData::QueueMarkedTile(player) (marked
//   0x10, not blocked, owned by the player; clears the mark). The start tile
//   is taken without these checks. EAX = the final read index. Caller
//   0x51a580 (area set-up, with a new AllocArea). ret 0x10.
// CGameData::MergeTileWord16Regions (0x0051c5e0): (x, y): looks at the
//   neighbours given by the offset table entries 1..6 (world+0x110a598):
//   the first with a non-zero word +0x16 gives the tile its word; every
//   later neighbour with another non-zero word has that id freed (byte 0 in
//   the 8192-id table at world+0xe125e8) and its region flooded with the
//   first word (FloodFillTileWord16). With no such neighbour the tile gets a
//   new id (CGameData::FindFreeId8192, marked 1 in the table). EAX = 0, or
//   the new id. ret 8.
// CGameData::MergeTileByte10Regions (0x0051ca00): the same for the byte
//   +0x10, over the neighbours that are not blocked (flag bit 0 of +0xa,
//   any value counts), with the 256-id table at world+0xe114dc
//   (FindFreeId256, FloodFillTileByte10). EAX = the number of unblocked
//   neighbours, or the new id. ret 8.
// CGameData::AssignWord16RegionsAround (0x0051c0f0): (x, y): for the
//   offset table entries 0..18 (the tile and two rings), a tile on the map
//   (unsigned compares) without a region id (word +0x16 == 0) whose own 19
//   offset tiles on the map are all unblocked (flag bit 0 of +0xa) and not
//   of terrain class 0x20 (mountain; terrain & 0xf0) gets a region through
//   CGameData::MergeTileWord16Regions. EAX (one caller tail-returns it) =
//   world + 0x110a6bc (the loop's table pointer). ret 8.
// CGameData::SplitTileWord16Region (0x0051c1f0): (x, y): the tile leaves
//   its region (word +0x16 = 0; `old` = its id before). Counts the offset
//   table neighbours 1..6 that are in `old` (no map check). None: the id is
//   freed (byte 0 at world+0xe125e8 + old). Only for 2..4 such neighbours
//   it checks whether the region falls apart: the six neighbours
//   (NeighbourX/NeighbourY, those on the map) in `old` get flag 0x10 of
//   +0xa, the others lose it; starting at the last such neighbour s, facing
//   the tile, it walks along the region (at each step it turns through the
//   directions upwards from the current one until a tile on the map in
//   `old` is found, moves there, clears its flag 0x10 and turns back by
//   one). After each step: if no neighbour of the tile is flagged any more,
//   the region is still connected and it stops. It is done when it is back
//   on s facing the same way as on its first move, or when s has no way
//   out at all; then every neighbour still flagged and in `old` gets a new
//   id (FindFreeId8192, marked 1) for its part (FloodFillTileWord16). Tiles
//   visited by the walk keep their flag 0x10 cleared. Callers ignore EAX.
//   ret 8.
// CGameData::SplitTileByte10Region (0x0051caf0): the same for the byte
//   +0x10 with the 256-id table at world+0xe114dc (FindFreeId256,
//   FloodFillTileByte10). ret 8.
// CGameData::SplitWord16RegionsAround (0x0051c080): (x, y): for the offset
//   table entries 0..18 (the tile and two rings), each tile on the map
//   (unsigned compares, map size re-read) with a region id (word +0x16 !=
//   0) gets CGameData::SplitTileWord16Region. EAX = 0 (the loop counter).
//   ret 8.
// All thiscall (ECX = world).

#include "game/enums/terrain.h"
#include "game/enums/directions.h"
#include "game/replacements.h"
#include "game/world.h"
#include "hooks.h"

#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

// Tile fields (re/structs.md "Tile"): Tile::walk_region is the "byte
// +0x10" and Tile::wide_region the "word +0x16" regions of the names; the
// id tables are world->walk_region_used (256 ids) and
// world->wide_region_used (8192 ids), the queue is world->tile_ring with
// world->tile_ring_index, the offset table world->offsets.
using layout::kTileBlocked;
constexpr std::uint32_t kTileRingEntries = 10000;
static_assert(sizeof(CGameData::tile_ring) / sizeof(layout::TilePosition) == kTileRingEntries);

// Offset table entries 1..6 are the six neighbours of a tile, 0..18 the tile
// and the two rings around it.
constexpr std::uint32_t kFirstNeighbourEntry = 1;
constexpr std::uint32_t kLastNeighbourEntry = 6;
constexpr std::uint32_t kTwoRingEntries = 19;
constexpr std::uint32_t kLastDirection = kDirectionCount - 1;

// The id tables (walk_region_used, wide_region_used): 1 = id in use.
constexpr std::uint8_t kIdFree = 0;
constexpr std::uint8_t kIdInUse = 1;

// Tile (x, y) with the original's 32-bit arithmetic (neighbours from the
// offset table and test frames off the map wrap).
layout::Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

std::uint32_t MapSize(CGameData* world) {
    return world->map_size;
}

// Ring slot 0 = (x, y), read = 0, write = 1.
void StartRing(CGameData* world, std::uint32_t x, std::uint32_t y) {
    world->tile_ring[0].x = static_cast<std::uint16_t>(x);
    world->tile_ring[0].y = static_cast<std::uint16_t>(y);
    world->tile_ring_index.read = 0;
    world->tile_ring_index.write = 1;
}

void AdvanceRead(CGameData* world) {
    std::uint32_t& read = world->tile_ring_index.read;
    read = read + 1 == kTileRingEntries ? 0 : read + 1;
}

// Calls step(nx, ny) for the six neighbours of (x, y), in the original's order.
template <typename Step>
void ForEachNeighbour(CGameData* world, std::uint32_t x, std::uint32_t y, Step step) {
    if (x != 0) {
        step(x - 1, y);
    }
    if (x != MapSize(world) - 1) {
        step(x + 1, y);
    }
    if (y != 0) {
        step(x, y - 1);
    }
    if (y != MapSize(world) - 1) {
        step(x, y + 1);
    }
    if (x != 0 && y != 0) {
        step(x - 1, y - 1);
    }
    const std::uint32_t last = MapSize(world) - 1;
    if (x != last && y != last) {
        step(x + 1, y + 1);
    }
}

// Runs the queue until it is empty: for each queued tile, visit(x, y).
template <typename Visit>
void RunQueue(CGameData* world, Visit visit) {
    do {
        const std::uint32_t read = world->tile_ring_index.read;
        const std::uint32_t x = world->tile_ring[read].x;
        const std::uint32_t y = world->tile_ring[read].y;
        visit(x, y);
        AdvanceRead(world);
    } while (world->tile_ring_index.read != world->tile_ring_index.write);
}

}  // namespace

using FloodFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x,
                                           std::uint32_t y, std::uint32_t value);

// logic_helpers.cpp
void __fastcall CGameData_QueueMarkedTileWithRoom(CGameData* world, void* edx, std::uint32_t x,
                                                           std::uint32_t y);
using MoveTileFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x,
                                              std::uint32_t y, std::uint32_t oldArea,
                                              std::uint32_t newArea);

// Purpose: Renumbers a whole connected region: every tile reachable from the start with the same region
// number gets the new one. Used when two regions merge.
void __fastcall CGameData_FloodFillTileWord16(CGameData* world, void*, std::uint32_t x,
                                                       std::uint32_t y, std::uint32_t value) {
    std::uint16_t& start = TileAt(world, x, y).wide_region;
    const std::uint32_t old = start;
    StartRing(world, x, y);
    start = static_cast<std::uint16_t>(value);
    // The original checks read != write before the first round (always true).
    RunQueue(world, [&](std::uint32_t px, std::uint32_t py) {
        ForEachNeighbour(world, px, py, [&](std::uint32_t nx, std::uint32_t ny) {
            CGameData_ReplaceTileWord16AndQueue(world, nullptr, nx, ny, old, value);
        });
    });
}

// Purpose: Like FloodFillTileWord16, for the other kind of region number.
void __fastcall CGameData_FloodFillTileByte10(CGameData* world, void*, std::uint32_t x,
                                                       std::uint32_t y, std::uint32_t value) {
    std::uint8_t& start = TileAt(world, x, y).walk_region;
    const std::uint32_t old = start;
    StartRing(world, x, y);
    start = static_cast<std::uint8_t>(value);
    RunQueue(world, [&](std::uint32_t px, std::uint32_t py) {
        ForEachNeighbour(world, px, py, [&](std::uint32_t nx, std::uint32_t ny) {
            CGameData_ReplaceTileByte10AndQueue(world, nullptr, nx, ny, old, value);
        });
    });
}

// Purpose: Gives one area number to a whole connected stretch of marked tiles of terrain types 5 to 7. Part
// of recomputing the areas.
void __fastcall CGameData_FloodMarkAreaTerrain5To7(CGameData* world, void*, std::uint32_t x,
                                                            std::uint32_t y, std::uint32_t value) {
    StartRing(world, x, y);
    RunQueue(world, [&](std::uint32_t px, std::uint32_t py) {
        CGameData_SetTileAreaMarked(world, nullptr, px, py, value);
        ForEachNeighbour(world, px, py, [&](std::uint32_t nx, std::uint32_t ny) {
            CGameData_QueueMarkedTileTerrain5To7(world, nullptr, nx, ny);
        });
    });
}

// Purpose: Gives one region number to a whole connected stretch of marked tiles. Part of recomputing the
// regions.
void __fastcall CGameData_FloodSetByte10MarkedTiles(CGameData* world, void*, std::uint32_t x,
                                                             std::uint32_t y, std::uint32_t value) {
    StartRing(world, x, y);
    RunQueue(world, [&](std::uint32_t px, std::uint32_t py) {
        TileAt(world, px, py).walk_region = static_cast<std::uint8_t>(value);
        ForEachNeighbour(world, px, py, [&](std::uint32_t nx, std::uint32_t ny) {
            CGameData_QueueMarkedTileNoOwner(world, nullptr, nx, ny);
        });
    });
}

// Purpose: Gives one word-16 region number to a connected stretch of marked
// tiles that have room around them (no blocked tile nearby); part of the
// area set-up (probably regions where large things can move or be built).
void __fastcall CGameData_FloodSetWord16RoomyTiles(CGameData* world, void*, std::uint32_t x,
                                                            std::uint32_t y, std::uint32_t value) {
    StartRing(world, x, y);
    RunQueue(world, [&](std::uint32_t px, std::uint32_t py) {
        TileAt(world, px, py).wide_region = static_cast<std::uint16_t>(value);
        ForEachNeighbour(world, px, py, [&](std::uint32_t nx, std::uint32_t ny) {
            CGameData_QueueMarkedTileWithRoom(world, nullptr, nx, ny);
        });
    });
}

// Purpose: One step of moving a whole area to a new number: if a tile belongs to the old area, move it and
// remember it so its neighbours get checked next.
void __fastcall CGameData_MoveTileToAreaAndQueue(CGameData* world, void*, std::uint32_t x,
                                                          std::uint32_t y, std::uint32_t oldArea,
                                                          std::uint32_t newArea) {
    // The area word, addressed as the original does: ((x*0x300 + y + 0x44d9) * 24),
    // which is Tile::area of TileOffset(x, y).
    const std::uint32_t area = TileAt(world, x, y).area;
    if (area != oldArea) {
        return;
    }
    CGameData_RemoveTileFromArea(world, nullptr, x, y);
    CGameData_AssignTileToArea(world, nullptr, x, y, newArea);
    std::uint32_t& write = world->tile_ring_index.write;
    world->tile_ring[write].x = static_cast<std::uint16_t>(x);
    world->tile_ring[write].y = static_cast<std::uint16_t>(y);
    const std::uint32_t next = write + 1;
    write = next == kTileRingEntries ? 0 : next;
}

S3RE_HOOK(0x0051c6c0, CGameData_FloodFillTileWord16, decltype(&CGameData_FloodFillTileWord16), Original_CGameData_FloodFillTileWord16,
          CGameData_FloodFillTileWord16);
S3RE_HOOK(0x0051c8a0, CGameData_FloodFillTileByte10, decltype(&CGameData_FloodFillTileByte10), Original_CGameData_FloodFillTileByte10,
          CGameData_FloodFillTileByte10);
S3RE_HOOK(0x0051cee0, CGameData_FloodMarkAreaTerrain5To7, decltype(&CGameData_FloodMarkAreaTerrain5To7),
          Original_CGameData_FloodMarkAreaTerrain5To7, CGameData_FloodMarkAreaTerrain5To7);
S3RE_HOOK(0x0051d450, CGameData_FloodSetByte10MarkedTiles, decltype(&CGameData_FloodSetByte10MarkedTiles),
          Original_CGameData_FloodSetByte10MarkedTiles, CGameData_FloodSetByte10MarkedTiles);
S3RE_HOOK(0x0051d2b0, CGameData_FloodSetWord16RoomyTiles, decltype(&CGameData_FloodSetWord16RoomyTiles),
          Original_CGameData_FloodSetWord16RoomyTiles, CGameData_FloodSetWord16RoomyTiles);
S3RE_HOOK(0x004e6430, CGameData_MoveTileToAreaAndQueue, decltype(&CGameData_MoveTileToAreaAndQueue),
          Original_CGameData_MoveTileToAreaAndQueue, CGameData_MoveTileToAreaAndQueue);

using MergeFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x, std::uint32_t y);

// Purpose: Moves all tiles connected to a starting tile from one area to another, spreading outwards like
// paint. Used when areas are joined or split, e.g. after territory changes.
void __fastcall CGameData_FloodMoveArea(CGameData* world, void*, std::uint32_t x, std::uint32_t y,
                                                 std::uint32_t newArea) {
    const std::uint32_t old = TileAt(world, x, y).area;
    StartRing(world, x, y);
    CGameData_RemoveTileFromArea(world, nullptr, x, y);
    CGameData_AssignTileToArea(world, nullptr, x, y, newArea);
    RunQueue(world, [&](std::uint32_t px, std::uint32_t py) {
        ForEachNeighbour(world, px, py, [&](std::uint32_t nx, std::uint32_t ny) {
            CGameData_MoveTileToAreaAndQueue(world, nullptr, nx, ny, old, newArea);
        });
    });
}

// Purpose: Puts a connected patch of marked tiles of one player into an area, spreading outwards from a
// start tile. Used when the map's areas are first set up (probably at game start).
void __fastcall CGameData_FloodAssignMarkedTiles(CGameData* world, void*, std::uint32_t x, std::uint32_t y,
                                                          std::uint32_t area, std::uint32_t player) {
    StartRing(world, x, y);
    RunQueue(world, [&](std::uint32_t px, std::uint32_t py) {
        CGameData_RemoveTileFromArea(world, nullptr, px, py);
        CGameData_AssignTileToArea(world, nullptr, px, py, area);
        ForEachNeighbour(world, px, py, [&](std::uint32_t nx, std::uint32_t ny) {
            CGameData_QueueMarkedTile(world, nullptr, nx, ny, player);
        });
    });
}

namespace {

// The neighbour from offset table entry k (1..6) of (x, y).
std::uint32_t OffsetNeighbourX(CGameData* world, std::uint32_t x, std::uint32_t k) {
    return x + static_cast<std::uint32_t>(world->offsets[k].dx);
}
std::uint32_t OffsetNeighbourY(CGameData* world, std::uint32_t y, std::uint32_t k) {
    return y + static_cast<std::uint32_t>(world->offsets[k].dy);
}

}  // namespace

// Purpose: When a tile becomes part of the walkable network (e.g. after something blocking it is removed),
// it joins the region of its neighbours; if it connects several regions they are merged into one;
// if it has no neighbour region, it starts a new one.
void __fastcall CGameData_MergeTileWord16Regions(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    std::uint32_t count = 0;
    std::uint32_t first = 0;
    for (std::uint32_t k = kFirstNeighbourEntry; k <= kLastNeighbourEntry; ++k) {
        const std::uint32_t nx = OffsetNeighbourX(world, x, k);
        const std::uint32_t ny = OffsetNeighbourY(world, y, k);
        const std::uint32_t id = TileAt(world, nx, ny).wide_region;
        if (id == 0) {
            continue;
        }
        if (++count == 1) {
            first = id;
            TileAt(world, x, y).wide_region = static_cast<std::uint16_t>(id);
        } else if (id != first) {
            world->wide_region_used[id] = kIdFree;
            CGameData_FloodFillTileWord16(world, nullptr, nx, ny, first);
        }
    }
    if (count != 0) {
        return;
    }
    const std::uint32_t id = CGameData_FindFreeId8192(world, nullptr);
    world->wide_region_used[id] = kIdInUse;
    TileAt(world, x, y).wide_region = static_cast<std::uint16_t>(id);
}

// Purpose: Like MergeTileWord16Regions, for the other kind of region (over unblocked tiles).
void __fastcall CGameData_MergeTileByte10Regions(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    std::uint32_t count = 0;
    std::uint32_t first = 0;
    for (std::uint32_t k = kFirstNeighbourEntry; k <= kLastNeighbourEntry; ++k) {
        const std::uint32_t nx = OffsetNeighbourX(world, x, k);
        const std::uint32_t ny = OffsetNeighbourY(world, y, k);
        const layout::Tile& tile = TileAt(world, nx, ny);
        if ((tile.flags & kTileBlocked) != 0) {
            continue;
        }
        const std::uint32_t id = tile.walk_region;
        if (++count == 1) {
            first = id;
            TileAt(world, x, y).walk_region = static_cast<std::uint8_t>(id);
        } else if (id != first) {
            world->walk_region_used[id] = kIdFree;
            CGameData_FloodFillTileByte10(world, nullptr, nx, ny, first);
        }
    }
    if (count != 0) {
        return;  // unlike MergeTileWord16Regions, which returns 0 here
    }
    const std::uint32_t id = CGameData_FindFreeId256(world, nullptr);
    world->walk_region_used[id] = kIdInUse;
    TileAt(world, x, y).walk_region = static_cast<std::uint8_t>(id);
}

S3RE_HOOK(0x004e62c0, CGameData_FloodMoveArea, decltype(&CGameData_FloodMoveArea), Original_CGameData_FloodMoveArea, CGameData_FloodMoveArea);
using FloodAssignFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x, std::uint32_t y,
                                                 std::uint32_t area, std::uint32_t player);
S3RE_HOOK(0x004e6cd0, CGameData_FloodAssignMarkedTiles, decltype(&CGameData_FloodAssignMarkedTiles), Original_CGameData_FloodAssignMarkedTiles,
          CGameData_FloodAssignMarkedTiles);
S3RE_HOOK(0x0051c5e0, CGameData_MergeTileWord16Regions, decltype(&CGameData_MergeTileWord16Regions), Original_CGameData_MergeTileWord16Regions,
          CGameData_MergeTileWord16Regions);
S3RE_HOOK(0x0051ca00, CGameData_MergeTileByte10Regions, decltype(&CGameData_MergeTileByte10Regions), Original_CGameData_MergeTileByte10Regions,
          CGameData_MergeTileByte10Regions);

// Purpose: After something changed near a tile, gives region numbers to the nearby tiles that should have
// one now (no blocked tile or mountain within two steps) but don't yet.
void __fastcall CGameData_AssignWord16RegionsAround(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    constexpr std::uint32_t kEntries = kTwoRingEntries;
    for (std::uint32_t k = 0; k < kEntries; ++k) {
        const std::uint32_t size = MapSize(world);
        const std::uint32_t nx = OffsetNeighbourX(world, x, k);
        const std::uint32_t ny = OffsetNeighbourY(world, y, k);
        if (nx >= size || ny >= size || TileAt(world, nx, ny).wide_region != 0) {
            continue;
        }
        bool clear = true;
        for (std::uint32_t j = 0; j < kEntries; ++j) {
            const std::uint32_t mx = OffsetNeighbourX(world, nx, j);
            const std::uint32_t my = OffsetNeighbourY(world, ny, j);
            if (mx >= size || my >= size) {
                continue;
            }
            const layout::Tile& tile = TileAt(world, mx, my);
            if ((tile.flags & kTileBlocked) != 0 || (tile.terrain & kTerrainClassMask) == kTerrainClassMountain) {
                clear = false;
            }
        }
        if (clear) {
            CGameData_MergeTileWord16Regions(world, nullptr, nx, ny);
        }
    }
    // The original leaves the loop's table pointer in EAX; its only caller, UnblockTile 0x51b770, passes it
    // on, and none of UnblockTile's reads it.
}

S3RE_HOOK(0x0051c0f0, CGameData_AssignWord16RegionsAround, decltype(&CGameData_AssignWord16RegionsAround), Original_CGameData_AssignWord16RegionsAround,
          CGameData_AssignWord16RegionsAround);

namespace {

// The two kinds of region ids that SplitTileRegion works on.
struct Word16Regions {
    using Id = std::uint16_t;
    static Id& Field(layout::Tile& tile) { return tile.wide_region; }
    static std::uint8_t* Ids(CGameData* world) { return world->wide_region_used; }
    static std::uint32_t NewId(CGameData* world) { return CGameData_FindFreeId8192(world, nullptr); }
    static void Fill(CGameData* world, std::uint32_t x, std::uint32_t y, std::uint32_t id) {
        CGameData_FloodFillTileWord16(world, nullptr, x, y, id);
    }
};

struct Byte10Regions {
    using Id = std::uint8_t;
    static Id& Field(layout::Tile& tile) { return tile.walk_region; }
    static std::uint8_t* Ids(CGameData* world) { return world->walk_region_used; }
    static std::uint32_t NewId(CGameData* world) { return CGameData_FindFreeId256(world, nullptr); }
    static void Fill(CGameData* world, std::uint32_t x, std::uint32_t y, std::uint32_t id) {
        CGameData_FloodFillTileByte10(world, nullptr, x, y, id);
    }
};

constexpr std::uint8_t kTileSplitMark = layout::kTileFloodMark;  // in Tile::flags

template <typename Regions>
void SplitTileRegion(CGameData* world, std::uint32_t x, std::uint32_t y) {
    auto id = [&](std::uint32_t tx, std::uint32_t ty) -> std::uint32_t {
        return Regions::Field(TileAt(world, tx, ty));
    };
    auto flags = [&](std::uint32_t tx, std::uint32_t ty) -> std::uint8_t& {
        return TileAt(world, tx, ty).flags;
    };
    auto onMap = [&](std::uint32_t tx, std::uint32_t ty) { return tx < MapSize(world) && ty < MapSize(world); };

    const std::uint32_t old = id(x, y);
    Regions::Field(TileAt(world, x, y)) = 0;
    std::uint32_t same = 0;
    for (std::uint32_t k = kFirstNeighbourEntry; k <= kLastNeighbourEntry; ++k) {
        if (id(OffsetNeighbourX(world, x, k), OffsetNeighbourY(world, y, k)) == old) {
            ++same;
        }
    }
    if (same == 0) {
        Regions::Ids(world)[old] = kIdFree;
        return;
    }
    if (same < 2 || same > 4) {
        return;
    }
    // Flag the neighbours in the region; remember the last one.
    std::uint32_t last = 0;
    for (std::uint32_t d = 0; d < kDirectionCount; ++d) {
        const std::uint32_t nx = NeighbourX(x, d);
        const std::uint32_t ny = NeighbourY(y, d);
        if (!onMap(nx, ny)) {
            continue;
        }
        if (id(nx, ny) == old) {
            flags(nx, ny) = static_cast<std::uint8_t>(flags(nx, ny) | kTileSplitMark);
            last = d;
        } else {
            flags(nx, ny) = static_cast<std::uint8_t>(flags(nx, ny) & ~kTileSplitMark);
        }
    }
    const std::uint32_t sx = NeighbourX(x, last);
    const std::uint32_t sy = NeighbourY(y, last);
    // Facing the tile: the opposite direction.
    constexpr std::uint32_t kHalfTurn = kDirectionCount / 2;
    std::uint32_t direction = last + kHalfTurn >= kDirectionCount ? last - kHalfTurn : last + kHalfTurn;
    flags(sx, sy) = static_cast<std::uint8_t>(flags(sx, sy) & ~kTileSplitMark);
    std::uint32_t cx = sx;
    std::uint32_t cy = sy;
    bool started = false;
    std::uint32_t firstDirection = 0;
    bool split = false;
    for (;;) {
        // One step of the walk.
        for (std::uint32_t tries = 1;; ++tries) {
            const std::uint32_t nx = NeighbourX(cx, direction);
            const std::uint32_t ny = NeighbourY(cy, direction);
            if (onMap(nx, ny) && id(nx, ny) == old) {
                if (started && cx == sx && cy == sy && firstDirection == direction) {
                    split = true;
                }
                cx = nx;
                cy = ny;
                if (!started) {
                    started = true;
                    firstDirection = direction;
                }
                direction = direction == 0 ? kLastDirection : direction - 1;
                flags(nx, ny) = static_cast<std::uint8_t>(flags(nx, ny) & ~kTileSplitMark);
                break;
            }
            if (tries == kDirectionCount && !started) {
                split = true;
            }
            direction = direction == kLastDirection ? 0 : direction + 1;
            if (tries == kDirectionCount) {
                break;
            }
        }
        bool flagged = false;
        for (std::uint32_t d = 0; d < kDirectionCount && !flagged; ++d) {
            flagged = (flags(NeighbourX(x, d), NeighbourY(y, d)) & kTileSplitMark) != 0;
        }
        if (!flagged) {
            return;  // every neighbour was reached: still one region
        }
        if (split) {
            break;
        }
    }
    for (std::uint32_t d = 0; d < kDirectionCount; ++d) {
        const std::uint32_t nx = NeighbourX(x, d);
        const std::uint32_t ny = NeighbourY(y, d);
        if (id(nx, ny) == old && (flags(nx, ny) & kTileSplitMark) != 0) {
            const std::uint32_t newId = Regions::NewId(world);
            Regions::Ids(world)[newId] = kIdInUse;
            Regions::Fill(world, nx, ny, newId);
        }
    }
}

}  // namespace

using SplitFn = void(__fastcall*)(CGameData* world, void* edx, std::uint32_t x, std::uint32_t y);

// Purpose: When a tile stops being part of the walkable network (e.g. something is built on it), its
// region may fall apart into pieces that can no longer reach each other; each cut-off piece gets a new
// region number.
void __fastcall CGameData_SplitTileWord16Region(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    SplitTileRegion<Word16Regions>(world, x, y);
}

// Purpose: Like SplitTileWord16Region, for the other kind of region number.
void __fastcall CGameData_SplitTileByte10Region(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    SplitTileRegion<Byte10Regions>(world, x, y);
}

// Purpose: After something changed near a tile, checks for every nearby tile with a region number whether
// its region has fallen apart.
std::uint32_t __fastcall CGameData_SplitWord16RegionsAround(CGameData* world, void*, std::uint32_t x,
                                                            std::uint32_t y) {
    for (std::uint32_t k = 0; k < 19; ++k) {
        const std::uint32_t nx = OffsetNeighbourX(world, x, k);
        const std::uint32_t ny = OffsetNeighbourY(world, y, k);
        const std::uint32_t size = MapSize(world);
        if (nx < size && ny < size && TileAt(world, nx, ny).wide_region != 0) {
            CGameData_SplitTileWord16Region(world, nullptr, nx, ny);
        }
    }
    return 0;
}

S3RE_HOOK(0x0051c1f0, CGameData_SplitTileWord16Region, decltype(&CGameData_SplitTileWord16Region), Original_CGameData_SplitTileWord16Region,
          CGameData_SplitTileWord16Region);
S3RE_HOOK(0x0051caf0, CGameData_SplitTileByte10Region, decltype(&CGameData_SplitTileByte10Region), Original_CGameData_SplitTileByte10Region,
          CGameData_SplitTileByte10Region);
S3RE_HOOK(0x0051c080, CGameData_SplitWord16RegionsAround, decltype(&CGameData_SplitWord16RegionsAround), Original_CGameData_SplitWord16RegionsAround,
          CGameData_SplitWord16RegionsAround);

}  // namespace s3re::game

// Flood fills over the map, with the world's tile ring (10,000 entries) as their queue, and the splitting and merging of walk
// regions (Tile::walk_region, ids 1..254) and wide regions (Tile::wide_region, ids 1..8190).
//
// Each fill puts the start tile into ring slot 0, then repeatedly takes the tile at the read index and offers its six
// neighbours to a step function, which pushes the ones it accepts at the write index. The ring is never checked for overflow
// (a frontier of 10,000 tiles would overwrite unread entries). A fill loops for ever if the new value equals the old one.
//
// When a tile leaves a region, SplitTile...Region checks whether the region falls apart, in the way of SplitAreaAtTile
// (area_split.cpp); each separate part gets a new id. When a tile becomes free, MergeTile...Regions joins the regions around
// it, or starts a new one.

#include "game/enums/terrain.h"
#include "game/enums/directions.h"
#include "game/replacements.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

// The in-use tables of the region ids are world->walk_region_used (256 ids) and world->wide_region_used (8192 ids).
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

// Tile (x, y), wrapping (neighbours from the offset table may be off the map).
layout::Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

std::uint32_t MapSize(CGameData* world) { return world->map_size; }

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

// Calls step(nx, ny) for the six neighbours of (x, y) that are on the map; the order counts.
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

// 0x51c6c0: Renumbers a whole connected region: every tile reachable from the start with the same region number gets
// the new one. Used when two regions merge.
void CGameData::FloodFillTileWord16(std::uint32_t x, std::uint32_t y, std::uint32_t value) {
    std::uint16_t& start = TileAt(this, x, y).wide_region;
    const std::uint32_t old = start;
    StartRing(this, x, y);
    start = static_cast<std::uint16_t>(value);
    RunQueue(this, [&](std::uint32_t px, std::uint32_t py) {
        ForEachNeighbour(this, px, py,
                         [&](std::uint32_t nx, std::uint32_t ny) { ReplaceTileWord16AndQueue(nx, ny, old, value); });
    });
}

// 0x51c8a0: Like FloodFillTileWord16, for the other kind of region number.
void CGameData::FloodFillTileByte10(std::uint32_t x, std::uint32_t y, std::uint32_t value) {
    std::uint8_t& start = TileAt(this, x, y).walk_region;
    const std::uint32_t old = start;
    StartRing(this, x, y);
    start = static_cast<std::uint8_t>(value);
    RunQueue(this, [&](std::uint32_t px, std::uint32_t py) {
        ForEachNeighbour(this, px, py,
                         [&](std::uint32_t nx, std::uint32_t ny) { ReplaceTileByte10AndQueue(nx, ny, old, value); });
    });
}

// 0x51cee0: Gives one area number to a whole connected stretch of marked tiles of terrain types 5 to 7. Part of
// recomputing the areas.
void CGameData::FloodMarkAreaTerrain5To7(std::uint32_t x, std::uint32_t y, std::uint32_t value) {
    StartRing(this, x, y);
    RunQueue(this, [&](std::uint32_t px, std::uint32_t py) {
        SetTileAreaMarked(px, py, value);
        ForEachNeighbour(this, px, py, [&](std::uint32_t nx, std::uint32_t ny) { QueueMarkedTileTerrain5To7(nx, ny); });
    });
}

// 0x51d450: Gives one region number to a whole connected stretch of marked tiles. Part of recomputing the regions.
void CGameData::FloodSetByte10MarkedTiles(std::uint32_t x, std::uint32_t y, std::uint32_t value) {
    StartRing(this, x, y);
    RunQueue(this, [&](std::uint32_t px, std::uint32_t py) {
        TileAt(this, px, py).walk_region = static_cast<std::uint8_t>(value);
        ForEachNeighbour(this, px, py, [&](std::uint32_t nx, std::uint32_t ny) { QueueMarkedTileNoOwner(nx, ny); });
    });
}

// 0x51d2b0: Gives one word-16 region number to a connected stretch of marked tiles that have room around them (no
// blocked tile nearby); part of the area set-up (probably regions where large things can move or be built).
void CGameData::FloodSetWord16RoomyTiles(std::uint32_t x, std::uint32_t y, std::uint32_t value) {
    StartRing(this, x, y);
    RunQueue(this, [&](std::uint32_t px, std::uint32_t py) {
        TileAt(this, px, py).wide_region = static_cast<std::uint16_t>(value);
        ForEachNeighbour(this, px, py, [&](std::uint32_t nx, std::uint32_t ny) { QueueMarkedTileWithRoom(nx, ny); });
    });
}

// 0x4e6430: One step of moving a whole area to a new number: if a tile belongs to the old area, move it and remember it
// so its neighbours get checked next.
void CGameData::MoveTileToAreaAndQueue(std::uint32_t x, std::uint32_t y, std::uint32_t oldArea, std::uint32_t newArea) {
    const std::uint32_t area = TileAt(this, x, y).area;
    if (area != oldArea) {
        return;
    }
    RemoveTileFromArea(x, y);
    AssignTileToArea(x, y, newArea);
    std::uint32_t& write = tile_ring_index.write;
    tile_ring[write].x = static_cast<std::uint16_t>(x);
    tile_ring[write].y = static_cast<std::uint16_t>(y);
    const std::uint32_t next = write + 1;
    write = next == kTileRingEntries ? 0 : next;
}

S3RE_METHOD(0x0051c6c0, CGameData::FloodFillTileWord16);
S3RE_METHOD(0x0051c8a0, CGameData::FloodFillTileByte10);
S3RE_METHOD(0x0051cee0, CGameData::FloodMarkAreaTerrain5To7);
S3RE_METHOD(0x0051d450, CGameData::FloodSetByte10MarkedTiles);
S3RE_METHOD(0x0051d2b0, CGameData::FloodSetWord16RoomyTiles);
S3RE_METHOD(0x004e6430, CGameData::MoveTileToAreaAndQueue);

// 0x4e62c0: Moves all tiles connected to a starting tile from one area to another, spreading outwards like paint. Used
// when areas are joined or split, e.g. after territory changes.
void CGameData::FloodMoveArea(std::uint32_t x, std::uint32_t y, std::uint32_t newArea) {
    const std::uint32_t old = TileAt(this, x, y).area;
    StartRing(this, x, y);
    RemoveTileFromArea(x, y);
    AssignTileToArea(x, y, newArea);
    RunQueue(this, [&](std::uint32_t px, std::uint32_t py) {
        ForEachNeighbour(this, px, py,
                         [&](std::uint32_t nx, std::uint32_t ny) { MoveTileToAreaAndQueue(nx, ny, old, newArea); });
    });
}

// 0x4e6cd0: Puts a connected patch of marked tiles of one player into an area, spreading outwards from a start tile.
// Used when the map's areas are first set up (probably at game start).
void CGameData::FloodAssignMarkedTiles(std::uint32_t x, std::uint32_t y, std::uint32_t area, std::uint32_t player) {
    StartRing(this, x, y);
    RunQueue(this, [&](std::uint32_t px, std::uint32_t py) {
        RemoveTileFromArea(px, py);
        AssignTileToArea(px, py, area);
        ForEachNeighbour(this, px, py, [&](std::uint32_t nx, std::uint32_t ny) { QueueMarkedTile(nx, ny, player); });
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

// 0x51c5e0: When a tile becomes part of the walkable network (e.g. after something blocking it is removed), it joins
// the region of its neighbours; if it connects several regions they are merged into one; if it has no neighbour region,
// it starts a new one.
void CGameData::MergeTileWord16Regions(std::uint32_t x, std::uint32_t y) {
    std::uint32_t count = 0;
    std::uint32_t first = 0;
    for (std::uint32_t k = kFirstNeighbourEntry; k <= kLastNeighbourEntry; ++k) {
        const std::uint32_t nx = OffsetNeighbourX(this, x, k);
        const std::uint32_t ny = OffsetNeighbourY(this, y, k);
        const std::uint32_t id = TileAt(this, nx, ny).wide_region;
        if (id == 0) {
            continue;
        }
        if (++count == 1) {
            first = id;
            TileAt(this, x, y).wide_region = static_cast<std::uint16_t>(id);
        } else if (id != first) {
            wide_region_used[id] = kIdFree;
            FloodFillTileWord16(nx, ny, first);
        }
    }
    if (count != 0) {
        return;
    }
    const std::uint32_t id = FindFreeId8192();
    wide_region_used[id] = kIdInUse;
    TileAt(this, x, y).wide_region = static_cast<std::uint16_t>(id);
}

// 0x51ca00: Like MergeTileWord16Regions, for the other kind of region (over unblocked tiles).
void CGameData::MergeTileByte10Regions(std::uint32_t x, std::uint32_t y) {
    std::uint32_t count = 0;
    std::uint32_t first = 0;
    for (std::uint32_t k = kFirstNeighbourEntry; k <= kLastNeighbourEntry; ++k) {
        const std::uint32_t nx = OffsetNeighbourX(this, x, k);
        const std::uint32_t ny = OffsetNeighbourY(this, y, k);
        const layout::Tile& tile = TileAt(this, nx, ny);
        if ((tile.flags & kTileBlocked) != 0) {
            continue;
        }
        const std::uint32_t id = tile.walk_region;
        if (++count == 1) {
            first = id;
            TileAt(this, x, y).walk_region = static_cast<std::uint8_t>(id);
        } else if (id != first) {
            walk_region_used[id] = kIdFree;
            FloodFillTileByte10(nx, ny, first);
        }
    }
    if (count != 0) {
        return;
    }
    const std::uint32_t id = FindFreeId256();
    walk_region_used[id] = kIdInUse;
    TileAt(this, x, y).walk_region = static_cast<std::uint8_t>(id);
}

S3RE_METHOD(0x004e62c0, CGameData::FloodMoveArea);
S3RE_METHOD(0x004e6cd0, CGameData::FloodAssignMarkedTiles);
S3RE_METHOD(0x0051c5e0, CGameData::MergeTileWord16Regions);
S3RE_METHOD(0x0051ca00, CGameData::MergeTileByte10Regions);

// 0x51c0f0: After something changed near a tile, gives region numbers to the nearby tiles that should have one now (no
// blocked tile or mountain within two steps) but don't yet.
void CGameData::AssignWord16RegionsAround(std::uint32_t x, std::uint32_t y) {
    constexpr std::uint32_t kEntries = kTwoRingEntries;
    for (std::uint32_t k = 0; k < kEntries; ++k) {
        const std::uint32_t size = MapSize(this);
        const std::uint32_t nx = OffsetNeighbourX(this, x, k);
        const std::uint32_t ny = OffsetNeighbourY(this, y, k);
        if (nx >= size || ny >= size || TileAt(this, nx, ny).wide_region != 0) {
            continue;
        }
        bool clear = true;
        for (std::uint32_t j = 0; j < kEntries; ++j) {
            const std::uint32_t mx = OffsetNeighbourX(this, nx, j);
            const std::uint32_t my = OffsetNeighbourY(this, ny, j);
            if (mx >= size || my >= size) {
                continue;
            }
            const layout::Tile& tile = TileAt(this, mx, my);
            if ((tile.flags & kTileBlocked) != 0 || (tile.terrain & kTerrainClassMask) == kTerrainClassMountain) {
                clear = false;
            }
        }
        if (clear) {
            MergeTileWord16Regions(nx, ny);
        }
    }
}

S3RE_METHOD(0x0051c0f0, CGameData::AssignWord16RegionsAround);

namespace {

// The two kinds of region ids that SplitTileRegion works on.
struct Word16Regions {
    using Id = std::uint16_t;
    static Id& Field(layout::Tile& tile) { return tile.wide_region; }
    static std::uint8_t* Ids(CGameData* world) { return world->wide_region_used; }
    static std::uint32_t NewId(CGameData* world) { return world->FindFreeId8192(); }
    static void Fill(CGameData* world, std::uint32_t x, std::uint32_t y, std::uint32_t id) {
        world->FloodFillTileWord16(x, y, id);
    }
};

struct Byte10Regions {
    using Id = std::uint8_t;
    static Id& Field(layout::Tile& tile) { return tile.walk_region; }
    static std::uint8_t* Ids(CGameData* world) { return world->walk_region_used; }
    static std::uint32_t NewId(CGameData* world) { return world->FindFreeId256(); }
    static void Fill(CGameData* world, std::uint32_t x, std::uint32_t y, std::uint32_t id) {
        world->FloodFillTileByte10(x, y, id);
    }
};

constexpr std::uint8_t kTileSplitMark = layout::kTileFloodMark;  // in Tile::flags

template <typename Regions>
void SplitTileRegion(CGameData* world, std::uint32_t x, std::uint32_t y) {
    auto id = [&](std::uint32_t tx, std::uint32_t ty) -> std::uint32_t {
        return Regions::Field(TileAt(world, tx, ty));
    };
    auto flags = [&](std::uint32_t tx, std::uint32_t ty) -> std::uint8_t& { return TileAt(world, tx, ty).flags; };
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

// 0x51c1f0: When a tile stops being part of the walkable network (e.g. something is built on it), its region may fall
// apart into pieces that can no longer reach each other; each cut-off piece gets a new region number.
void CGameData::SplitTileWord16Region(std::uint32_t x, std::uint32_t y) { SplitTileRegion<Word16Regions>(this, x, y); }

// 0x51caf0: Like SplitTileWord16Region, for the other kind of region number.
void CGameData::SplitTileByte10Region(std::uint32_t x, std::uint32_t y) { SplitTileRegion<Byte10Regions>(this, x, y); }

// 0x51c080: After something changed near a tile, checks for every nearby tile with a region number whether its region
// has fallen apart.
std::uint32_t CGameData::SplitWord16RegionsAround(std::uint32_t x, std::uint32_t y) {
    for (std::uint32_t k = 0; k < 19; ++k) {
        const std::uint32_t nx = OffsetNeighbourX(this, x, k);
        const std::uint32_t ny = OffsetNeighbourY(this, y, k);
        const std::uint32_t size = MapSize(this);
        if (nx < size && ny < size && TileAt(this, nx, ny).wide_region != 0) {
            SplitTileWord16Region(nx, ny);
        }
    }
    return 0;
}

S3RE_METHOD(0x0051c1f0, CGameData::SplitTileWord16Region);
S3RE_METHOD(0x0051caf0, CGameData::SplitTileByte10Region);
S3RE_METHOD(0x0051c080, CGameData::SplitWord16RegionsAround);

}  // namespace s3re::game

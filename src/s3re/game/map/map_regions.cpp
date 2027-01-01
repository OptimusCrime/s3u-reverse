// Building the region and area numbers of a fresh map. Five passes over the map:
// 1. every tile gets the temporary mark 0x10;
// 2. walk regions: the connected unblocked tiles;
// 3. water tiles with the objects 0x0d..0x10 set flag 0x80 on the 61 tiles around them;
// 4. economy areas: the connected unblocked tiles of one owner; and water bodies: connected tiles of terrain 5..7 without
//    flag 0x80;
// 5. wide regions: connected tiles with no blocked tile and no terrain class 0x20 within two steps. The tiles around are read
//    even for x or y near 0 (two tiles before the map: other world fields).

#include "game/call.h"
#include "game/enums/terrain.h"
#include "game/replacements.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using layout::Tile;

// Tile flags (re/structs.md "Tile").
constexpr std::uint8_t kFlagBlocked = layout::kTileBlocked;
constexpr std::uint8_t kFlagMark = layout::kTileFloodMark;
constexpr std::uint8_t kFlagNearHarbourWater = layout::kTileFlag80;
constexpr std::uint8_t kNoOwner = 0xff;
// Entries 0..60 of the offset table world->offsets (re/structs.md "MapOffset").
constexpr std::uint32_t kWaterMarkEntries = 61;
// Pass 3: water (terrain 0..7) carrying one of the objects 13..16 (0x0d..0x10).
constexpr std::uint8_t kLastWaterTerrain = 7;
constexpr std::uint8_t kFirstWaterObject = 13;
constexpr std::uint8_t kLastWaterObject = 16;

constexpr std::int32_t kRow = static_cast<std::int32_t>(kTileRowBytes);  // x + 1
constexpr std::int32_t kColumn = static_cast<std::int32_t>(kTileBytes);  // y + 1

Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) { return TileAtOffset(world, TileOffset(x, y)); }

std::uint32_t MapSize(CGameData* world) { return world->map_size; }

std::uint8_t& Flags(CGameData* world, std::uint32_t x, std::uint32_t y) { return TileAt(world, x, y).flags; }

// Calls visit(x, y) for every map tile, y outer and x inner, with mapSize
// re-read after each tile (the flood fills don't change it).
template <typename Visit>
void ForEachTile(CGameData* world, Visit visit) {
    for (std::uint32_t y = 0; y < MapSize(world); ++y) {
        for (std::uint32_t x = 0; x < MapSize(world); ++x) {
            visit(x, y);
        }
    }
}

void MarkAllTiles(CGameData* world) {
    ForEachTile(world, [&](std::uint32_t x, std::uint32_t y) { Flags(world, x, y) |= kFlagMark; });
}

bool IsMarkedAndFree(std::uint8_t flags) { return (flags & kFlagMark) != 0 && (flags & kFlagBlocked) == 0; }

// Pass 3's object test: water tiles carrying objects 13..16 (0x0d..0x10;
// probably harbour or ship-related objects) mark their surroundings.
void MarkSurroundingsOfWaterObjects(CGameData* world) {
    ForEachTile(world, [&](std::uint32_t x, std::uint32_t y) {
        Tile& tile = TileAt(world, x, y);
        tile.flags |= kFlagMark;
        const std::uint8_t object = tile.object;
        if (tile.terrain > kLastWaterTerrain || object < kFirstWaterObject || object > kLastWaterObject) {
            return;
        }
        for (std::uint32_t entry = 0; entry < kWaterMarkEntries; ++entry) {
            const std::uint32_t nx = x + static_cast<std::uint32_t>(world->offsets[entry].dx);
            const std::uint32_t ny = y + static_cast<std::uint32_t>(world->offsets[entry].dy);
            if (world->IsOnMap(nx, ny) != 0) {
                Flags(world, nx, ny) |= kFlagNearHarbourWater;
            }
        }
    });
}

// The two rings around a tile (relative byte steps), as pass 5 tests them.
constexpr std::int32_t kTwoRings[] = {
    kRow,
    -kRow,
    kColumn,
    -kColumn,
    kRow + kColumn,
    -kRow - kColumn,
    2 * kRow,
    2 * kRow + kColumn,
    2 * kRow + 2 * kColumn,
    kRow + 2 * kColumn,
    2 * kColumn,
    -kRow + kColumn,
    -2 * kRow,
    -2 * kRow - kColumn,
    -2 * kRow - 2 * kColumn,
    -kRow - 2 * kColumn,
    -2 * kColumn,
    kRow - kColumn,
};

// `tile` is a tile's 32-bit byte offset from the world (TileOffset); the
// ring tiles of edge tiles lie before or after the map.
bool HasRoomAround(CGameData* world, std::uint32_t tile) {
    if ((TileAtOffset(world, tile).terrain & kTerrainClassMask) == kTerrainClassMountain) {
        return false;
    }
    for (const std::int32_t step : kTwoRings) {
        const Tile& other = TileAtOffset(world, tile + static_cast<std::uint32_t>(step));
        if ((other.flags & kFlagBlocked) != 0 || (other.terrain & kTerrainClassMask) == kTerrainClassMountain) {
            return false;
        }
    }
    return true;
}

}  // namespace

// 0x51a580: After a map was loaded or generated, numbers its connected walkable regions, splits the players' land into
// economy areas, numbers the lakes and seas, and numbers the wide open regions used by path finding.
void CGameData::BuildRegionsAndAreas() {
    MarkAllTiles(this);
    ForEachTile(this, [&](std::uint32_t x, std::uint32_t y) {
        std::uint8_t& flags = Flags(this, x, y);
        if (!IsMarkedAndFree(flags)) {
            return;
        }
        const std::uint32_t id = FindFreeId256();
        walk_region_used[id] = 1;
        flags &= static_cast<std::uint8_t>(~kFlagMark);
        FloodSetByte10MarkedTiles(x, y, id);
    });

    MarkSurroundingsOfWaterObjects(this);

    ForEachTile(this, [&](std::uint32_t x, std::uint32_t y) {
        Tile& tile = TileAt(this, x, y);
        std::uint8_t& flags = tile.flags;
        const std::uint8_t owner = tile.owner;
        if (IsMarkedAndFree(flags) && owner != kNoOwner) {
            const std::uint32_t area = AllocArea(owner);
            flags &= static_cast<std::uint8_t>(~kFlagMark);
            FloodAssignMarkedTiles(x, y, area, owner);
        }
        const std::uint8_t terrain = tile.terrain;
        if ((flags & kFlagMark) != 0 && terrain >= 5 && terrain <= 7 && (flags & kFlagNearHarbourWater) == 0) {
            const std::uint32_t id = FindFreeId4096();
            ids4096_used[id] = 1;
            flags &= static_cast<std::uint8_t>(~kFlagMark);
            FloodMarkAreaTerrain5To7(x, y, id);
        }
    });

    MarkAllTiles(this);
    ForEachTile(this, [&](std::uint32_t x, std::uint32_t y) {
        const std::uint32_t tile = TileOffset(x, y);
        std::uint8_t& flags = TileAtOffset(this, tile).flags;
        if (!IsMarkedAndFree(flags) || !HasRoomAround(this, tile)) {
            return;
        }
        const std::uint32_t id = FindFreeId8192();
        wide_region_used[id] = 1;
        flags &= static_cast<std::uint8_t>(~kFlagMark);
        FloodSetWord16RoomyTiles(x, y, id);
    });
    MapSize(this);
}

S3RE_METHOD(0x0051a580, CGameData::BuildRegionsAndAreas);

}  // namespace s3re::game

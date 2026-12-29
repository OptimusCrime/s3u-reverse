// Random scattering of map features, used by CGameData::GenerateRandomMap (0x5166d0)
// when it builds a world (each is called several times there, 0x51b010 94
// times). All draw from CGameData::Random, so the order of the draws below
// is part of the behaviour.
//
// Shared pieces (int32 arithmetic as in the original):
//   blocks   = mapSize / 64 (signed, truncated toward zero)
//   coord(r) = ((Random() & 0xffff) * r) / 65536 (32-bit product, signed
//              division truncated toward zero): a random coordinate in
//              [0, r) for a sane r
//   offsets  = the table at world+0x110a588 (int32 dx, dy; 16-byte stride)
// Tile fields (tile (x, y) at world+0x67444 + (x*0x300 + y)*24): +0x6
// terrain, +0x7 an object/resource byte, +0xa flags (bit 0 = blocked), +0x11
// another resource byte.
//
// CGameData::ScatterTileByte11 (0x0051ad40): (base, density): rounds while
//   round < (blocks*blocks*density) >> 3 (unsigned). Each round draws a
//   centre (x = coord(mapSize), y = coord(mapSize)), a count k = (Random &
//   0x3f) + 32 and a threshold t = (Random & 0x7fff) + 0x8000; then for the
//   first k offsets, a tile strictly inside the map (signed 1 <= x, y <
//   mapSize-1) whose terrain & 0xf0 is 0x20 or 0x80 and whose byte +0x11 is
//   0 gets, if (Random & 0xffff) < t, byte +0x11 = (Random & 0xffff) % 15 +
//   base + 1 (low byte). ret 8.
// CGameData::ScatterTerrainNear (0x0051aed0): (required, terrain, density):
//   rounds while round < (blocks*blocks*density) / 8 (signed, truncated).
//   Each round draws a centre as above, then 8 times a tile (x + (Random &
//   0x1f) - 16, y + (Random & 0x1f) - 16): strictly inside the map, byte +0x7
//   == 0 and CGameData::IsNeighbourhoodTerrain(tile, required) -> terrain
//   = `terrain` (low byte). ret 0xc.
// CGameData::ScatterObjects (0x0051b010): (required, object, density,
//   blockMode, extra): rounds while round < (blocks*blocks*density) >> 1
//   (unsigned). Each round draws a tile (coord(mapSize-2) + 1, twice); if
//   IsNeighbourhoodTerrain(tile, required) and CGameData::AreOffsetTilesClear
//   (tile, blockMode + extra == 3 ? 19 : 7): byte +0x7 = object (low byte),
//   and with blockMode 1 the tile, with blockMode 2 the tile and its six
//   neighbours, get flag bit 0 of +0xa. ret 0x14.
// CGameData::ScatterObjectGroups (0x0051b1a0): (required, low, high,
//   density, blockMode, extra): rounds while round < (blocks*blocks*density)
//   >> 4 (unsigned). Each round draws a centre (coord(mapSize-2) + 1, twice)
//   and a count k = (Random & 0xf) + 4; then k times a random offset entry
//   (Random & 0x1ff) relative to the centre; a tile on the map (signed 0 <=
//   x, y < mapSize) that passes the same two checks as in ScatterObjects
//   gets byte +0x7 = low + ((Random & 0xffff) * (high - low + 1)) >> 16
//   (unsigned shift, low byte) and the same blocking. ret 0x18.
// All thiscall (ECX = world); callers ignore EAX.

#include "game/enums/resources.h"
#include "game/enums/terrain.h"
#include "game/replacements.h"
#include "game/world.h"
#include "hooks.h"

#include <cstdint>
#include <initializer_list>

namespace s3re::game {

namespace {

using layout::kTileBlocked;
using layout::Tile;

// Tiles are carried as 32-bit byte offsets from the world (TileOffset) and
// stepped to their neighbours like in the original.
constexpr std::int32_t kRow = static_cast<std::int32_t>(kTileRowBytes);  // x + 1
constexpr std::int32_t kColumn = static_cast<std::int32_t>(kTileBytes);   // y + 1

// ScatterTileByte11: resources go into mountains and terrain class 0x80
// (unknown); each cluster covers 32..95 offset entries and fills a tile with
// a chance of (32768..65535) / 65536.
constexpr std::uint32_t kMinClusterEntries = 32;
constexpr std::uint32_t kMinFillThreshold = 32768;

std::uint32_t TileOffsetXY(std::int32_t x, std::int32_t y) {
    return TileOffset(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y));
}

Tile& TileAt(CGameData* world, std::uint32_t tile) {
    return TileAtOffset(world, tile);
}

std::int32_t MapSize(CGameData* world) {
    return static_cast<std::int32_t>(world->map_size);
}

// (blocks * blocks * density) as the original's 32-bit imul chain.
std::uint32_t BlockArea(CGameData* world, std::uint32_t density) {
    const std::int32_t blocks = MapSize(world) / 64;
    return static_cast<std::uint32_t>(blocks) * static_cast<std::uint32_t>(blocks) * density;
}

std::uint32_t Random16(CGameData* world) {
    return CGameData_Random(world, nullptr) & 0xffffu;
}

// ((Random & 0xffff) * range) / 65536, signed 32-bit, truncated toward zero.
std::int32_t RandomCoordinate(CGameData* world, std::int32_t range) {
    const auto product = static_cast<std::int32_t>(Random16(world) * static_cast<std::uint32_t>(range));
    return product / 65536;
}

bool StrictlyInside(CGameData* world, std::int32_t x, std::int32_t y) {
    const std::int32_t last = MapSize(world) - 1;
    return x >= 1 && x < last && y >= 1 && y < last;
}

std::int32_t OffsetX(CGameData* world, std::uint32_t entry) {
    return world->offsets[entry].dx;
}
std::int32_t OffsetY(CGameData* world, std::uint32_t entry) {
    return world->offsets[entry].dy;
}

// The tile check shared by ScatterObjects and ScatterObjectGroups.
bool CanPlaceObject(CGameData* world, std::int32_t x, std::int32_t y, std::uint32_t required,
                    std::uint32_t blockMode, std::uint32_t extra) {
    const auto ux = static_cast<std::uint32_t>(x);
    const auto uy = static_cast<std::uint32_t>(y);
    return CGameData_IsNeighbourhoodTerrain(world, nullptr, ux, uy, required) != 0 &&
           CGameData_AreOffsetTilesClear(world, nullptr, ux, uy, blockMode + extra == 3 ? 19 : 7) != 0;
}

void BlockTiles(CGameData* world, std::uint32_t tile, std::uint32_t blockMode) {
    if (blockMode == 1) {
        TileAt(world, tile).flags |= kTileBlocked;
    } else if (blockMode == 2) {
        for (const std::int32_t step : {0, kRow, -kRow, kColumn, -kColumn, kRow + kColumn, -kRow - kColumn}) {
            TileAt(world, tile + step).flags |= kTileBlocked;
        }
    }
}

}  // namespace

using Scatter2Fn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t a, std::uint32_t b);
using Scatter3Fn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t a, std::uint32_t b,
                                              std::uint32_t c);
using Scatter6Fn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t a, std::uint32_t b,
                                              std::uint32_t c, std::uint32_t d, std::uint32_t e, std::uint32_t f);

// Purpose: Map generation: scatters clusters of a resource value over suitable land (probably the hidden
// resources a geologist finds: coal, iron, gold, stone).
void __fastcall CGameData_ScatterTileByte11(CGameData* world, void*, std::uint32_t base,
                                                     std::uint32_t density) {
    for (std::uint32_t round = 0; round < BlockArea(world, density) >> 3; ++round) {
        const std::int32_t x = RandomCoordinate(world, MapSize(world));
        const std::int32_t y = RandomCoordinate(world, MapSize(world));
        const std::uint32_t count = (CGameData_Random(world, nullptr) & 0x3fu) + kMinClusterEntries;
        const std::uint32_t threshold = (CGameData_Random(world, nullptr) & 0x7fffu) + kMinFillThreshold;
        for (std::uint32_t entry = 0; entry < count; ++entry) {
            const std::int32_t tx = OffsetX(world, entry) + x;
            const std::int32_t ty = OffsetY(world, entry) + y;
            if (!StrictlyInside(world, tx, ty)) {
                continue;
            }
            const std::uint32_t tile = TileOffsetXY(tx, ty);
            const std::uint8_t terrainClass = TileAt(world, tile).terrain & kTerrainClassMask;
            if ((terrainClass != kTerrainClassMountain && terrainClass != kTerrainClassSnow) ||
                TileAt(world, tile).resources != 0) {
                continue;
            }
            if (Random16(world) < threshold) {
                TileAt(world, tile).resources =
                    static_cast<std::uint8_t>(Random16(world) % kResourceMaxAmount + base + 1);
            }
        }
    }
}

// Purpose: Map generation: sprinkles patches of a terrain type into another terrain, to vary the landscape.
void __fastcall CGameData_ScatterTerrainNear(CGameData* world, void*, std::uint32_t required,
                                                      std::uint32_t terrain, std::uint32_t density) {
    auto rounds = [&] { return static_cast<std::int32_t>(BlockArea(world, density)) / 8; };
    if (rounds() <= 0) {
        return;
    }
    std::int32_t round = 0;
    do {
        const std::int32_t x = RandomCoordinate(world, MapSize(world));
        const std::int32_t y = RandomCoordinate(world, MapSize(world));
        for (int i = 0; i < 8; ++i) {
            const std::int32_t tx = static_cast<std::int32_t>(CGameData_Random(world, nullptr) & 0x1fu) + x - 16;
            const std::int32_t ty = static_cast<std::int32_t>(CGameData_Random(world, nullptr) & 0x1fu) + y - 16;
            if (!StrictlyInside(world, tx, ty)) {
                continue;
            }
            const std::uint32_t tile = TileOffsetXY(tx, ty);
            if (TileAt(world, tile).object == 0 &&
                CGameData_IsNeighbourhoodTerrain(world, nullptr, static_cast<std::uint32_t>(tx),
                                                 static_cast<std::uint32_t>(ty), required) != 0) {
                TileAt(world, tile).terrain = static_cast<std::uint8_t>(terrain);
            }
        }
        ++round;
    } while (round < rounds());
}

// Purpose: Map generation: places single objects (probably trees, stones and decorations) on random
// suitable tiles, optionally making them block movement.
std::uint32_t __fastcall CGameData_ScatterObjects(CGameData* world, void*, std::uint32_t required,
                                                  std::uint32_t object, std::uint32_t density,
                                                  std::uint32_t blockMode, std::uint32_t extra) {
    for (std::uint32_t round = 0; round < BlockArea(world, density) >> 1; ++round) {
        const std::int32_t x = RandomCoordinate(world, MapSize(world) - 2) + 1;
        const std::int32_t y = RandomCoordinate(world, MapSize(world) - 2) + 1;
        if (!CanPlaceObject(world, x, y, required, blockMode, extra)) {
            continue;
        }
        const std::uint32_t tile = TileOffsetXY(x, y);
        TileAt(world, tile).object = static_cast<std::uint8_t>(object);
        BlockTiles(world, tile, blockMode);
    }
    return 0;
}

// Purpose: Map generation: places groups of objects around random centres (probably forests or rock
// fields), each object picked from a range of types.
void __fastcall CGameData_ScatterObjectGroups(CGameData* world, void*, std::uint32_t required,
                                                       std::uint32_t low, std::uint32_t high, std::uint32_t density,
                                                       std::uint32_t blockMode, std::uint32_t extra) {
    for (std::uint32_t round = 0; round < BlockArea(world, density) >> 4; ++round) {
        const std::int32_t x = RandomCoordinate(world, MapSize(world) - 2) + 1;
        const std::int32_t y = RandomCoordinate(world, MapSize(world) - 2) + 1;
        const std::uint32_t count = (CGameData_Random(world, nullptr) & 0xfu) + 4u;
        for (std::uint32_t i = 0; i < count; ++i) {
            const std::uint32_t entry = CGameData_Random(world, nullptr) & 0x1ffu;
            const std::int32_t tx = OffsetX(world, entry) + x;
            const std::int32_t ty = OffsetY(world, entry) + y;
            const std::int32_t size = MapSize(world);
            if (tx < 0 || tx >= size || ty < 0 || ty >= size) {
                continue;
            }
            if (!CanPlaceObject(world, tx, ty, required, blockMode, extra)) {
                continue;
            }
            const std::uint32_t tile = TileOffsetXY(tx, ty);
            const std::uint32_t spread = (Random16(world) * (high - low + 1u)) >> 16;
            TileAt(world, tile).object = static_cast<std::uint8_t>(spread + low);
            BlockTiles(world, tile, blockMode);
        }
    }
}

S3RE_HOOK(0x0051ad40, CGameData_ScatterTileByte11, decltype(&CGameData_ScatterTileByte11), Original_CGameData_ScatterTileByte11,
          CGameData_ScatterTileByte11);
S3RE_HOOK(0x0051aed0, CGameData_ScatterTerrainNear, decltype(&CGameData_ScatterTerrainNear), Original_CGameData_ScatterTerrainNear,
          CGameData_ScatterTerrainNear);
using Scatter5Fn = decltype(&CGameData_ScatterObjects);
S3RE_HOOK(0x0051b010, CGameData_ScatterObjects, Scatter5Fn, Original_CGameData_ScatterObjects,
          CGameData_ScatterObjects);
S3RE_HOOK(0x0051b1a0, CGameData_ScatterObjectGroups, decltype(&CGameData_ScatterObjectGroups), Original_CGameData_ScatterObjectGroups,
          CGameData_ScatterObjectGroups);

// ---------------------------------------------------------------------------
// CGameData::ReplaceTerrainNextTo (0x00519270): (terrain, neighbour,
// replacement): for x = 1 .. mapSize-2, inner y = 1 .. mapSize-2 (signed
// compares; mapSize at world+0x2d2d0 re-read per step), a tile whose
// terrain byte +0x6 equals `terrain` (zero-extended, 32-bit compare) and
// that has one of the six neighbours (x+1, y), (x-1, y), (x, y-1),
// (x, y+1), (x+1, y+1), (x-1, y-1) with terrain `neighbour` gets terrain
// `replacement` (low byte). Works in place, so a replaced tile can make the
// next one match. Called four times by CGameData::GenerateRandomMap (map generation,
// probably to put transition terrain such as beaches along borders).
// thiscall, ret 0xc; EAX is clobbered by every caller (void here).
// ---------------------------------------------------------------------------

// Purpose: Map generation: turns tiles of one terrain into another where they border a third (probably to
// add transition terrain, e.g. shore along water).
void __fastcall CGameData_ReplaceTerrainNextTo(CGameData* world, void*, std::uint32_t terrain, std::uint32_t neighbour,
                                               std::uint32_t replacement) {
    // mapSize re-read per step.
    for (std::int32_t x = 1; x < MapSize(world) - 1; ++x) {
        for (std::int32_t y = 1; y < MapSize(world) - 1; ++y) {
            const std::uint32_t tile = TileOffsetXY(x, y);
            if (TileAt(world, tile).terrain != terrain) {
                continue;
            }
            static constexpr std::int32_t kNeighbours[] = {kRow, -kRow, -kColumn, kColumn, kRow + kColumn, -kRow - kColumn};
            for (const std::int32_t step : kNeighbours) {
                if (TileAt(world, tile + static_cast<std::uint32_t>(step)).terrain == neighbour) {
                    TileAt(world, tile).terrain = static_cast<std::uint8_t>(replacement);
                    break;
                }
            }
        }
    }
}

using ReplaceNextToFn = decltype(&CGameData_ReplaceTerrainNextTo);
S3RE_HOOK(0x00519270, CGameData_ReplaceTerrainNextTo, ReplaceNextToFn, Original_CGameData_ReplaceTerrainNextTo,
          CGameData_ReplaceTerrainNextTo);

// ---------------------------------------------------------------------------
// CGameData::ExpandTerrain (0x00519440): (terrain, into): one growth step:
// ReplaceTerrainNextTo(into, terrain, 0xf0), then ReplaceTerrainType(0xf0,
// terrain). Every tile of `into` that touches `terrain` becomes `terrain`;
// the temporary 0xf0 keeps a converted tile from spreading further in the
// same step. EAX = ReplaceTerrainType's (mapSize - 1). thiscall, ret 8.
// Called 29 times by CGameData::GenerateRandomMap (e.g. (0x40, 0x10): mountains grow
// into grass).
//
// CGameData::MarkTerrainEdge (0x0051a2e0): (terrain): for x = 1 ..
// mapSize-2, inner y = 1 .. mapSize-2 (signed, mapSize re-read), a tile of
// `terrain` (32-bit compare of the zero-extended byte) with one of its six
// neighbours (x, y-1), (x, y+1), (x-1, y), (x+1, y), (x+1, y+1), (x-1, y-1)
// neither `terrain` nor 0xf3 gets terrain 0xf3. In place, so a marked tile
// no longer counts as a foreign neighbour. CGameData::ReplaceTerrainF3
// (0x51a400) later turns the marks into a border terrain. EAX = mapSize - 1.
// thiscall, ret 4. Called 4 times by CGameData::GenerateRandomMap, always with 0x10.
// ---------------------------------------------------------------------------

using ExpandTerrainFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t terrain,
                                                   std::uint32_t into);
using MarkTerrainEdgeFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t terrain);

namespace {
constexpr std::uint32_t kGrowthMark = 0xf0;
constexpr std::uint32_t kEdgeMark = 0xf3;
constexpr std::int32_t kSixNeighbours[] = {-kRow, kRow, -kColumn, kColumn, kRow + kColumn, -kRow - kColumn};
}  // namespace

// Purpose: Map generation: lets a terrain (e.g. mountains, desert) grow by one tile into a neighbouring
// terrain all along its border.
void __fastcall CGameData_ExpandTerrain(CGameData* world, void*, std::uint32_t terrain, std::uint32_t into) {
    CGameData_ReplaceTerrainNextTo(world, nullptr, into, terrain, kGrowthMark);
    CGameData_ReplaceTerrainType(world, nullptr, kGrowthMark, terrain);
}

// Purpose: Map generation: marks the outer edge of a terrain (tiles bordering another terrain) so that a
// later step can turn the edge into transition terrain.
void __fastcall CGameData_MarkTerrainEdge(CGameData* world, void*, std::uint32_t terrain) {
    // mapSize re-read per step.
    for (std::int32_t x = 1; x < MapSize(world) - 1; ++x) {
        for (std::int32_t y = 1; y < MapSize(world) - 1; ++y) {
            const std::uint32_t tile = TileOffsetXY(x, y);
            if (TileAt(world, tile).terrain != terrain) {
                continue;
            }
            for (const std::int32_t step : kSixNeighbours) {
                const std::uint32_t neighbour = TileAt(world, tile + static_cast<std::uint32_t>(step)).terrain;
                if (neighbour != terrain && neighbour != kEdgeMark) {
                    TileAt(world, tile).terrain = static_cast<std::uint8_t>(kEdgeMark);
                    break;
                }
            }
        }
    }
    static_cast<std::uint32_t>(MapSize(world) - 1);
}

S3RE_HOOK(0x00519440, CGameData_ExpandTerrain, decltype(&CGameData_ExpandTerrain), Original_CGameData_ExpandTerrain,
          CGameData_ExpandTerrain);
S3RE_HOOK(0x0051a2e0, CGameData_MarkTerrainEdge, decltype(&CGameData_MarkTerrainEdge), Original_CGameData_MarkTerrainEdge,
          CGameData_MarkTerrainEdge);

}  // namespace s3re::game

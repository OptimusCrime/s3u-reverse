// Random scattering of map features, used by CGameData::GenerateRandomMap when it builds a world. All draw from
// CGameData::Random, so the order of the draws below is part of the behaviour. The number of rounds follows the density and
// the map's size in blocks of 64 tiles.

#include "game/enums/resources.h"
#include "game/enums/terrain.h"
#include "game/replacements.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <initializer_list>

namespace s3re::game {

namespace {

using layout::kTileBlocked;
using layout::Tile;

// Tiles are carried as 32-bit byte offsets from the world (TileOffset) and stepped to their neighbours.
constexpr std::int32_t kRow = static_cast<std::int32_t>(kTileRowBytes);  // x + 1
constexpr std::int32_t kColumn = static_cast<std::int32_t>(kTileBytes);  // y + 1

// ScatterTileByte11: resources go into mountains and terrain class 0x80
// (unknown); each cluster covers 32..95 offset entries and fills a tile with
// a chance of (32768..65535) / 65536.
constexpr std::uint32_t kMinClusterEntries = 32;
constexpr std::uint32_t kMinFillThreshold = 32768;

std::uint32_t TileOffsetXY(std::int32_t x, std::int32_t y) {
    return TileOffset(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y));
}

Tile& TileAt(CGameData* world, std::uint32_t tile) { return TileAtOffset(world, tile); }

std::int32_t MapSize(CGameData* world) { return static_cast<std::int32_t>(world->map_size); }

// blocks * blocks * density (wrapping).
std::uint32_t BlockArea(CGameData* world, std::uint32_t density) {
    const std::int32_t blocks = MapSize(world) / 64;
    return static_cast<std::uint32_t>(blocks) * static_cast<std::uint32_t>(blocks) * density;
}

std::uint32_t Random16(CGameData* world) { return world->Random() & 0xffffu; }

// ((Random & 0xffff) * range) / 65536, signed 32-bit, truncated toward zero.
std::int32_t RandomCoordinate(CGameData* world, std::int32_t range) {
    const auto product = static_cast<std::int32_t>(Random16(world) * static_cast<std::uint32_t>(range));
    return product / 65536;
}

bool StrictlyInside(CGameData* world, std::int32_t x, std::int32_t y) {
    const std::int32_t last = MapSize(world) - 1;
    return x >= 1 && x < last && y >= 1 && y < last;
}

std::int32_t OffsetX(CGameData* world, std::uint32_t entry) { return world->offsets[entry].dx; }
std::int32_t OffsetY(CGameData* world, std::uint32_t entry) { return world->offsets[entry].dy; }

// The tile check shared by ScatterObjects and ScatterObjectGroups.
bool CanPlaceObject(CGameData* world, std::int32_t x, std::int32_t y, std::uint32_t required, std::uint32_t blockMode,
                    std::uint32_t extra) {
    const auto ux = static_cast<std::uint32_t>(x);
    const auto uy = static_cast<std::uint32_t>(y);
    return world->IsNeighbourhoodTerrain(ux, uy, required) != 0 &&
           world->AreOffsetTilesClear(ux, uy, blockMode + extra == 3 ? 19 : 7) != 0;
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

// 0x51ad40: Map generation: scatters clusters of a resource value over suitable land (probably the hidden resources a
// geologist finds: coal, iron, gold, stone).
void CGameData::ScatterTileByte11(std::uint32_t base, std::uint32_t density) {
    for (std::uint32_t round = 0; round < BlockArea(this, density) >> 3; ++round) {
        const std::int32_t x = RandomCoordinate(this, MapSize(this));
        const std::int32_t y = RandomCoordinate(this, MapSize(this));
        const std::uint32_t count = (this->Random() & 0x3fu) + kMinClusterEntries;
        const std::uint32_t threshold = (this->Random() & 0x7fffu) + kMinFillThreshold;
        for (std::uint32_t entry = 0; entry < count; ++entry) {
            const std::int32_t tx = OffsetX(this, entry) + x;
            const std::int32_t ty = OffsetY(this, entry) + y;
            if (!StrictlyInside(this, tx, ty)) {
                continue;
            }
            const std::uint32_t tile = TileOffsetXY(tx, ty);
            const std::uint8_t terrainClass = TileAt(this, tile).terrain & kTerrainClassMask;
            if ((terrainClass != kTerrainClassMountain && terrainClass != kTerrainClassSnow) ||
                TileAt(this, tile).resources != 0) {
                continue;
            }
            if (Random16(this) < threshold) {
                TileAt(this, tile).resources =
                    static_cast<std::uint8_t>(Random16(this) % kResourceMaxAmount + base + 1);
            }
        }
    }
}

// 0x51aed0: Map generation: sprinkles patches of a terrain type into another terrain, to vary the landscape.
void CGameData::ScatterTerrainNear(std::uint32_t required, std::uint32_t terrain, std::uint32_t density) {
    auto rounds = [&] { return static_cast<std::int32_t>(BlockArea(this, density)) / 8; };
    if (rounds() <= 0) {
        return;
    }
    std::int32_t round = 0;
    do {
        const std::int32_t x = RandomCoordinate(this, MapSize(this));
        const std::int32_t y = RandomCoordinate(this, MapSize(this));
        for (int i = 0; i < 8; ++i) {
            const std::int32_t tx = static_cast<std::int32_t>(this->Random() & 0x1fu) + x - 16;
            const std::int32_t ty = static_cast<std::int32_t>(this->Random() & 0x1fu) + y - 16;
            if (!StrictlyInside(this, tx, ty)) {
                continue;
            }
            const std::uint32_t tile = TileOffsetXY(tx, ty);
            if (TileAt(this, tile).object == 0 &&
                IsNeighbourhoodTerrain(static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty), required) != 0) {
                TileAt(this, tile).terrain = static_cast<std::uint8_t>(terrain);
            }
        }
        ++round;
    } while (round < rounds());
}

// 0x51b010: Map generation: places single objects (probably trees, stones and decorations) on random suitable tiles,
// optionally making them block movement.
std::uint32_t CGameData::ScatterObjects(std::uint32_t required, std::uint32_t object, std::uint32_t density,
                                        std::uint32_t blockMode, std::uint32_t extra) {
    for (std::uint32_t round = 0; round < BlockArea(this, density) >> 1; ++round) {
        const std::int32_t x = RandomCoordinate(this, MapSize(this) - 2) + 1;
        const std::int32_t y = RandomCoordinate(this, MapSize(this) - 2) + 1;
        if (!CanPlaceObject(this, x, y, required, blockMode, extra)) {
            continue;
        }
        const std::uint32_t tile = TileOffsetXY(x, y);
        TileAt(this, tile).object = static_cast<std::uint8_t>(object);
        BlockTiles(this, tile, blockMode);
    }
    return 0;
}

// 0x51b1a0: Map generation: places groups of objects around random centres (probably forests or rock fields), each
// object picked from a range of types.
void CGameData::ScatterObjectGroups(std::uint32_t required, std::uint32_t low, std::uint32_t high,
                                    std::uint32_t density, std::uint32_t blockMode, std::uint32_t extra) {
    for (std::uint32_t round = 0; round < BlockArea(this, density) >> 4; ++round) {
        const std::int32_t x = RandomCoordinate(this, MapSize(this) - 2) + 1;
        const std::int32_t y = RandomCoordinate(this, MapSize(this) - 2) + 1;
        const std::uint32_t count = (this->Random() & 0xfu) + 4u;
        for (std::uint32_t i = 0; i < count; ++i) {
            const std::uint32_t entry = this->Random() & 0x1ffu;
            const std::int32_t tx = OffsetX(this, entry) + x;
            const std::int32_t ty = OffsetY(this, entry) + y;
            const std::int32_t size = MapSize(this);
            if (tx < 0 || tx >= size || ty < 0 || ty >= size) {
                continue;
            }
            if (!CanPlaceObject(this, tx, ty, required, blockMode, extra)) {
                continue;
            }
            const std::uint32_t tile = TileOffsetXY(tx, ty);
            const std::uint32_t spread = (Random16(this) * (high - low + 1u)) >> 16;
            TileAt(this, tile).object = static_cast<std::uint8_t>(spread + low);
            BlockTiles(this, tile, blockMode);
        }
    }
}

S3RE_METHOD(0x0051ad40, CGameData::ScatterTileByte11);
S3RE_METHOD(0x0051aed0, CGameData::ScatterTerrainNear);
S3RE_METHOD(0x0051b010, CGameData::ScatterObjects);
S3RE_METHOD(0x0051b1a0, CGameData::ScatterObjectGroups);

// Every tile of `terrain` with a neighbour of terrain `neighbour` becomes `replacement`. Works in place, so a replaced tile
// can make the next one match.

// 0x519270: Map generation: turns tiles of one terrain into another where they border a third (probably to add
// transition terrain, e.g. shore along water).
void CGameData::ReplaceTerrainNextTo(std::uint32_t terrain, std::uint32_t neighbour, std::uint32_t replacement) {
    // mapSize re-read per step.
    for (std::int32_t x = 1; x < MapSize(this) - 1; ++x) {
        for (std::int32_t y = 1; y < MapSize(this) - 1; ++y) {
            const std::uint32_t tile = TileOffsetXY(x, y);
            if (TileAt(this, tile).terrain != terrain) {
                continue;
            }
            static constexpr std::int32_t kNeighbours[] = {kRow,    -kRow,          -kColumn,
                                                           kColumn, kRow + kColumn, -kRow - kColumn};
            for (const std::int32_t step : kNeighbours) {
                if (TileAt(this, tile + static_cast<std::uint32_t>(step)).terrain == neighbour) {
                    TileAt(this, tile).terrain = static_cast<std::uint8_t>(replacement);
                    break;
                }
            }
        }
    }
}

S3RE_METHOD(0x00519270, CGameData::ReplaceTerrainNextTo);

// Every tile of `into` that touches `terrain` becomes `terrain`; the temporary 0xf0 keeps a converted tile from spreading
// further in the same step.
//
// MarkTerrainEdge: a tile of `terrain` with a neighbour that is neither `terrain` nor 0xf3 gets terrain 0xf3; in place, so a
// marked tile no longer counts as a foreign neighbour. ReplaceTerrainF3 later turns the marks into a border terrain.

namespace {
constexpr std::uint32_t kGrowthMark = 0xf0;
constexpr std::uint32_t kEdgeMark = 0xf3;
constexpr std::int32_t kSixNeighbours[] = {-kRow, kRow, -kColumn, kColumn, kRow + kColumn, -kRow - kColumn};
}  // namespace

// 0x519440: Map generation: lets a terrain (e.g. mountains, desert) grow by one tile into a neighbouring terrain all
// along its border.
void CGameData::ExpandTerrain(std::uint32_t terrain, std::uint32_t into) {
    ReplaceTerrainNextTo(into, terrain, kGrowthMark);
    ReplaceTerrainType(kGrowthMark, terrain);
}

// 0x51a2e0: Map generation: marks the outer edge of a terrain (tiles bordering another terrain) so that a later step
// can turn the edge into transition terrain.
void CGameData::MarkTerrainEdge(std::uint32_t terrain) {
    // mapSize re-read per step.
    for (std::int32_t x = 1; x < MapSize(this) - 1; ++x) {
        for (std::int32_t y = 1; y < MapSize(this) - 1; ++y) {
            const std::uint32_t tile = TileOffsetXY(x, y);
            if (TileAt(this, tile).terrain != terrain) {
                continue;
            }
            for (const std::int32_t step : kSixNeighbours) {
                const std::uint32_t neighbour = TileAt(this, tile + static_cast<std::uint32_t>(step)).terrain;
                if (neighbour != terrain && neighbour != kEdgeMark) {
                    TileAt(this, tile).terrain = static_cast<std::uint8_t>(kEdgeMark);
                    break;
                }
            }
        }
    }
    static_cast<std::uint32_t>(MapSize(this) - 1);
}

S3RE_METHOD(0x00519440, CGameData::ExpandTerrain);
S3RE_METHOD(0x0051a2e0, CGameData::MarkTerrainEdge);

}  // namespace s3re::game

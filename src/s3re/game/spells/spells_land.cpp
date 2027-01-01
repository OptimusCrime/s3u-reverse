// The spells that change the land: spells 0..3 transform the terrain around a spot, spell 4 puts stones on free land, spell
// 30 (TreeCurse) plants trees. The terrain transform is also used by UpdateEnvironment for a burning tree (kind 32).
//
// TransformTerrainAround works on a TerrainGrid placed around the spot and clamped to the map (on a map smaller than the grid
// it reaches before the map, as in the original): from every ring offset that may change, SpreadTerrainTransform floods the
// grid so that the new terrain and its surroundings can border each other through the kind's chain of terrains
// (NextTransformTerrain, CanTerrainsBorder); a flood that can't make it fit is undone. Then the changed cells are written
// back.
//
// The effects' delays use the C runtime's rand, not the simulation's generator.

#include "game/environment/map_effects.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/objects.h"
#include "game/enums/spells.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/world.h"
#include "msvc6/random.h"
#include "registration.h"

#include <cstddef>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

namespace {

using layout::MapEffect;
using layout::MapOffset;
using layout::Tile;

// The transform kinds: spells 0..3, and the ground around a burning tree.
constexpr std::uint32_t kKindSwamp = Value(Spell::DrainSwamp);
constexpr std::uint32_t kKindSnow = Value(Spell::MeltSnow);
constexpr std::uint32_t kKindDesertify = Value(Spell::MakeDesert);
constexpr std::uint32_t kKindGreenDesert = Value(Spell::GreenDesert);
constexpr std::uint32_t kKindStones = Value(Spell::CreateStones);  // only IsTransformableTerrain: where stones may lie
constexpr std::uint32_t kKindTreeCurse =
    Value(Spell::TreeCurse);                    // only IsTransformableTerrain (TreeCurse checks inline)
constexpr std::uint32_t kKindBurntGround = 32;  // UpdateEnvironment, burning tree 0xf4

constexpr std::uint32_t kChainStart = 0xff;  // NextTransformTerrain's "from" for the fill's start

}  // namespace

// The grid of TransformTerrainAround.
constexpr std::int32_t kGridStride = 64;
struct TerrainGrid {
    std::uint32_t kind;                                 // 0x0000
    std::int32_t x0, y0;                                // 0x0004 map position of cell (0, 0)
    std::int32_t cx, cy;                                // 0x000c the centre's cell
    std::int32_t side;                                  // 0x0014 cells per row and column (at most 64)
    std::uint8_t can_change[kGridStride][kGridStride];  // 0x0018 [gx][gy] 1 = may change, 0 = not (border)
    std::uint8_t terrain[kGridStride][kGridStride];     // 0x1018 [gx][gy] the new terrain
};

// Defined below.

namespace {
static_assert(sizeof(TerrainGrid) == 0x2018);
static_assert(offsetof(TerrainGrid, side) == 0x14);
static_assert(offsetof(TerrainGrid, can_change) == 0x18);
static_assert(offsetof(TerrainGrid, terrain) == 0x1018);

// SpreadTerrainTransform's marks (its copy of can_change).
constexpr std::uint8_t kMarkFixed = 0;
constexpr std::uint8_t kMarkOpen = 1;
constexpr std::uint8_t kMarkDone = 2;

constexpr std::uint32_t kTileRingSize = 10000;
constexpr std::int32_t kDirections = 6;
constexpr std::int32_t kSeenRingOffsets = 7;    // tiles whose seen_object loses bit 0x400
constexpr std::uint16_t kSeenWornPath = 0x400;  // seen_object: worn path (re/structs.md)

// CreateStones places one of the 11 largest stones (Tile::object 0x73..0x7d).
constexpr std::uint32_t kStoneVariants = 11;

constexpr std::uint8_t kCreateStonesBlockingFlags = 0x0f;  // Tile::flags
constexpr std::uint8_t kTreeCurseBlockingFlags = 0x0d;
constexpr std::uint8_t kTreeCurseNeighbourFlags = layout::kTileBlocked | layout::kTileBuildingFootprint;

constexpr std::uint32_t kStoneChance = 5000;  // of 65536, per ring offset
constexpr std::int32_t kStoneClearance = 19;  // ring offsets that must be empty
constexpr std::uint32_t kEffectDelays = 8;    // rand() % 8 ticks
constexpr std::uint32_t kStoneSparkleTicks = 12;
constexpr std::uint32_t kStoneSparkleGraphics = 0xd0030;  // raw-ok: graphics id (file 0xd, image 0x30), not an offset
constexpr std::uint32_t kSpellSound = 0x60;

// GodlyEvents.cpp lines of the assertions in NextTransformTerrain.
constexpr std::int32_t kSwampChainEndLine = 588;  // 0x24c
constexpr std::int32_t kSnowChainEndLine = 598;   // 0x256

bool OnMap(const CGameData* world, std::int32_t x, std::int32_t y) {
    const auto size = static_cast<std::int32_t>(world->map_size);
    return x >= 0 && x < size && y >= 0 && y < size;
}

// The tile at map (x, y), wrapping (the grid may reach before the map on maps smaller than it).
Tile& TileAtMap(CGameData* world, std::int32_t x, std::int32_t y) {
    return TileAtOffset(world, TileOffset(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y)));
}

// rand() % 8 with C's signed remainder (rand() is never negative).
std::uint32_t EffectDelay() {
    // (signed remainder)
    return static_cast<std::uint32_t>(static_cast<int>(msvc6::Rand()) % static_cast<int>(kEffectDelays));
}

// TransformTerrainAround's grid origin on one axis: centred, clamped to
// 0..size-side (signed; the upper limit wins, so it is negative on a map
// smaller than the grid).
std::int32_t GridOrigin(std::int32_t centre, std::int32_t half, std::int32_t limit) {
    std::int32_t origin = centre - half;
    if (origin < 0) {
        origin = 0;
    }
    return origin < limit ? origin : limit;
}

}  // namespace

// 0x548a10: Tells whether a land-changing spell (or the fire of a burning tree) may change a tile of this terrain.
bool CGameData::IsTransformableTerrain(std::uint32_t kind, std::uint32_t terrain) {
    switch (kind) {
    case kKindSwamp: return IsOneOf(terrain, {kTerrainClassSwamp, kTerrainSwampEdge, kTerrainSwampyGrass});
    case kKindSnow: return IsOneOf(terrain, {kTerrainClassSnow, kTerrainSnowEdge, kTerrainSnowyMountain});
    case kKindDesertify:
        return IsOneOf(terrain, {kTerrainGrass, kTerrainGrass18, kTerrainGrass19, kTerrainDesertEdge,
                                 kTerrainDesertGrass, kTerrainGrass24, kTerrainWornPath, kTerrainField});
    case kKindGreenDesert: return IsOneOf(terrain, {kTerrainClassDesert, kTerrainDesertEdge, kTerrainDesertGrass});
    case kKindStones:
        return IsOneOf(terrain, {kTerrainGrass, kTerrainGrass18, kTerrainGrass19, kTerrainDesertEdge,
                                 kTerrainDesertGrass, kTerrainGrass24, kTerrainWornPath, kTerrainClassDesert});
    case kKindTreeCurse: return (terrain & kTerrainClassMask) == kTerrainClassGrass && terrain != kTerrainWornPath;
    case kKindBurntGround:
        return IsOneOf(terrain, {kTerrainGrass, kTerrainGrass18, kTerrainGrass19, kTerrainGrass24, kTerrainMuddyGrass,
                                 kTerrainMudEdge});
    default: return false;
    }
}

// 0x548bb0: The terrain a tile gets when the transform reaches it from a tile of terrain `from`: each kind changes the
// land along a chain (e.g. swamp: grass in the middle, then grass-swamp edges).
std::uint8_t CGameData::NextTransformTerrain(std::uint32_t kind, std::uint32_t from) {
    // Each chain: start, then the terrain after each element; 0 for anything else.
    struct Chain {
        std::uint8_t start;
        std::uint8_t steps[3][2];
        std::int32_t assert_line;  // the last element is an assertion (0: none)
        std::uint32_t last;
    };
    static constexpr Chain kSwamp = {
        kTerrainGrass,
        {{kTerrainGrass, kTerrainSwampyGrass}, {kTerrainSwampyGrass, kTerrainSwampEdge}, {0, 0}},
        kSwampChainEndLine,
        kTerrainSwampEdge};
    static constexpr Chain kSnow = {
        kTerrainClassMountain,
        {{kTerrainClassMountain, kTerrainSnowyMountain}, {kTerrainSnowyMountain, kTerrainSnowEdge}, {0, 0}},
        kSnowChainEndLine,
        kTerrainSnowEdge};
    static constexpr Chain kDesertify = {kTerrainClassDesert,
                                         {{kTerrainClassDesert, kTerrainDesertEdge},
                                          {kTerrainDesertEdge, kTerrainDesertGrass},
                                          {kTerrainDesertGrass, kTerrainGrass}},
                                         0,
                                         0};
    static constexpr Chain kGreenDesert = {
        kTerrainGrass, {{kTerrainGrass, kTerrainDesertGrass}, {kTerrainDesertGrass, kTerrainDesertEdge}, {0, 0}}, 0, 0};
    static constexpr Chain kBurntGround = {kTerrainClassMud,
                                           {{kTerrainClassMud, kTerrainMudEdge},
                                            {kTerrainMudEdge, kTerrainMuddyGrass},
                                            {kTerrainMuddyGrass, kTerrainGrass}},
                                           0,
                                           0};
    const Chain* chain = nullptr;
    switch (kind) {
    case kKindSwamp: chain = &kSwamp; break;
    case kKindSnow: chain = &kSnow; break;
    case kKindDesertify: chain = &kDesertify; break;
    case kKindGreenDesert: chain = &kGreenDesert; break;
    case kKindBurntGround: chain = &kBurntGround; break;
    default: return 0;
    }
    if (from == kChainStart) {
        return chain->start;
    }
    for (const auto& step : chain->steps) {
        if (step[0] != 0 && from == step[0]) {
            return step[1];
        }
    }
    if (chain->assert_line != 0 && from == chain->last) {
        Win32_ThrowAssertmentFailed(texts::kHelp.c_str(), texts::kGodlyEventsFile.c_str(), chain->assert_line);
    }
    return 0;
}

// 0x548d50: Tells whether a tile of terrain b may lie next to one of terrain a, so that the transform needs no edge
// between them.
bool CGameData::CanTerrainsBorder(std::uint32_t a, std::uint32_t b) {
    switch (a) {
    case kTerrainGrass:
        // 0x11: grass at a mountain's edge; 0x60..0x63: streams; 0x70, 0x71: unknown.
        return IsOneOf(b, {kTerrainGrass, 0x11, kTerrainShore, kTerrainGrass18, kTerrainGrass19, kTerrainDesertGrass,
                           kTerrainSwampyGrass, 0x60, 0x61, 0x62, 0x63, 0x70, 0x71, kTerrainField, kTerrainMuddyGrass,
                           kTerrainGrass24, kTerrainWornPath});
    case kTerrainSwampyGrass: return IsOneOf(b, {kTerrainGrass, kTerrainSwampyGrass, kTerrainSwampEdge});
    case kTerrainSwampEdge: return IsOneOf(b, {kTerrainSwampyGrass, kTerrainSwampEdge, kTerrainClassSwamp});
    case kTerrainClassMountain:  // 0x21, 0x22: a mountain's foot and probably a variant
        return IsOneOf(b, {kTerrainClassMountain, 0x21, 0x22, kTerrainSnowyMountain});
    case kTerrainSnowyMountain: return IsOneOf(b, {kTerrainClassMountain, kTerrainSnowyMountain, kTerrainSnowEdge});
    case kTerrainSnowEdge: return IsOneOf(b, {kTerrainSnowyMountain, kTerrainSnowEdge, kTerrainClassSnow});
    case kTerrainClassDesert: return IsOneOf(b, {kTerrainClassDesert, kTerrainDesertEdge});
    case kTerrainDesertEdge: return IsOneOf(b, {kTerrainClassDesert, kTerrainDesertEdge, kTerrainDesertGrass});
    case kTerrainDesertGrass: return IsOneOf(b, {kTerrainDesertEdge, kTerrainDesertGrass, kTerrainGrass});
    case kTerrainClassMud: return IsOneOf(b, {kTerrainClassMud, kTerrainMudEdge});
    case kTerrainMudEdge: return IsOneOf(b, {kTerrainClassMud, kTerrainMudEdge, kTerrainMuddyGrass});
    case kTerrainMuddyGrass: return IsOneOf(b, {kTerrainMudEdge, kTerrainMuddyGrass, kTerrainGrass});
    default: return false;
    }
}

// 0x548760: Spreads a terrain transform from one grid cell: the cell gets the kind's main terrain and the land around
// it changes outwards as far as it can, with edge terrains in between; if it would reach land that may not change, the
// whole spread is undone.
void CGameData::SpreadTerrainTransform(TerrainGrid* grid, std::uint32_t gx, std::uint32_t gy) {
    const std::size_t bytes = static_cast<std::uint32_t>(grid->side) * kGridStride;
    std::uint8_t marks[kGridStride * kGridStride];
    std::uint8_t savedTerrain[kGridStride * kGridStride];
    std::memcpy(marks, grid->can_change, bytes);
    std::memcpy(savedTerrain, grid->terrain, bytes);
    std::uint8_t* const terrain = &grid->terrain[0][0];
    bool failed = false;

    layout::TilePosition* const ring = tile_ring;
    layout::Ring1000Indices& index = tile_ring_index;
    ring[0].x = static_cast<std::uint16_t>(gx);
    index.read = 0;
    index.write = 1;
    ring[0].y = static_cast<std::uint16_t>(gy);
    const std::uint32_t start = gx * kGridStride + gy;
    terrain[start] = NextTransformTerrain(grid->kind, kChainStart);
    marks[start] = kMarkDone;
    (&grid->can_change[0][0])[start] = 0;

    while (index.read != index.write) {
        const std::uint32_t cx = ring[index.read].x;
        const std::uint32_t cy = ring[index.read].y;
        const std::uint32_t current = cx * kGridStride + cy;
        for (std::int32_t direction = 0; direction < kDirections; ++direction) {
            const std::uint32_t nx = NeighbourX(cx, static_cast<std::uint32_t>(direction));
            const std::uint32_t ny = NeighbourY(cy, static_cast<std::uint32_t>(direction));
            const std::uint32_t next = nx * kGridStride + ny;
            std::uint8_t& mark = marks[next];
            // A done neighbour that can't border this cell spoils the fill.
            if (mark == kMarkDone && !CanTerrainsBorder(terrain[current], terrain[next])) {
                failed = true;
                continue;
            }
            if (CanTerrainsBorder(terrain[current], terrain[next])) {
                continue;
            }
            if (mark == kMarkFixed) {
                failed = true;
                continue;
            }
            if (mark != kMarkOpen) {
                continue;
            }
            terrain[next] = NextTransformTerrain(grid->kind, terrain[current]);
            ring[index.write].x = static_cast<std::uint16_t>(nx);
            mark = kMarkDone;
            ring[index.write].y = static_cast<std::uint16_t>(ny);
            if (++index.write == kTileRingSize) {
                index.write = 0;
            }
        }
        if (++index.read == kTileRingSize) {
            index.read = 0;
        }
        if (failed) {
            std::memcpy(grid->terrain, savedTerrain, bytes);
            break;
        }
    }
}

// 0x548380: Changes the terrain around a spot (a land spell, or the ground around a burning tree): returns whether any tile
// changed.
bool CGameData::TransformTerrainAround(std::uint32_t kind, std::int32_t x, std::int32_t y) {
    TerrainGrid grid;
    grid.kind = kind;
    const std::int32_t side = g_spellGridSides[kind];
    const std::int32_t half = side / 2;
    const std::int32_t limit = static_cast<std::int32_t>(map_size) - side;
    grid.side = side;
    grid.x0 = GridOrigin(x, half, limit);
    grid.y0 = GridOrigin(y, half, limit);
    grid.cx = x - grid.x0;
    grid.cy = y - grid.y0;

    // 0x548434: the cells; the border never changes.
    for (std::int32_t gx = 0; gx < grid.side; ++gx) {
        for (std::int32_t gy = 0; gy < grid.side; ++gy) {
            const std::uint8_t terrain = TileAtMap(this, grid.x0 + gx, grid.y0 + gy).terrain;
            grid.terrain[gx][gy] = terrain;
            const bool border = gx == 0 || gx == grid.side - 1 || gy == 0 || gy == grid.side - 1;
            grid.can_change[gx][gy] = border ? 0 : static_cast<std::uint8_t>(IsTransformableTerrain(kind, terrain));
        }
    }

    // Spread from the ring offsets around the centre.
    for (std::int32_t i = 0; i < g_spellRingCounts[kind]; ++i) {
        const MapOffset& o = offsets[i];
        const std::int32_t gx = o.dx + grid.cx;
        const std::int32_t gy = o.dy + grid.cy;
        if (gx >= 0 && gx < grid.side && gy >= 0 && gy < grid.side && grid.can_change[gx][gy] != 0) {
            SpreadTerrainTransform(&grid, static_cast<std::uint32_t>(gx), static_cast<std::uint32_t>(gy));
        }
    }

    // 0x548537: write the changed cells back.
    bool changed = false;
    for (std::int32_t gx = 0; gx < grid.side; ++gx) {
        for (std::int32_t gy = 0; gy < grid.side; ++gy) {
            const std::int32_t tx = grid.x0 + gx;
            const std::int32_t ty = grid.y0 + gy;
            Tile& tile = TileAtMap(this, tx, ty);
            if (tile.terrain == grid.terrain[gx][gy]) {
                continue;
            }
            tile.terrain = grid.terrain[gx][gy];
            changed = true;
            tile.draw_flags |= layout::kTileDrawRedraw;
            for (std::int32_t k = 0; k < kSeenRingOffsets; ++k) {
                const MapOffset& o = offsets[k];
                const std::uint32_t nx = static_cast<std::uint32_t>(o.dx + gx + grid.x0);
                const std::uint32_t ny = static_cast<std::uint32_t>(o.dy + gy + grid.y0);
                if (IsOnMap(nx, ny)) {
                    TileAtOffset(this, TileOffset(nx, ny)).seen_object &= static_cast<std::uint16_t>(~kSeenWornPath);
                }
            }
            if (kind == kKindSwamp) {
                tile.object = 0;
                UnblockTile(static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty));
            } else if (kind == kKindSnow) {
                UnblockTile(static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty));
            } else if (kind == kKindDesertify || kind == kKindGreenDesert || kind == kKindBurntGround) {
                const bool keep = (tile.flags & layout::kTileBlocked) != 0 ||
                                  (tile.object >= kObjectFirstStone && tile.object <= kObjectStoneUsedUp);
                if (!keep) {
                    tile.object = 0;
                }
            }
        }
    }

    // 0x5486f4: green desert wears paths on building footprints.
    if (kind == kKindGreenDesert) {
        for (std::int32_t gx = 0; gx < grid.side; ++gx) {
            for (std::int32_t gy = 0; gy < grid.side; ++gy) {
                const std::int32_t tx = grid.x0 + gx;
                const std::int32_t ty = grid.y0 + gy;
                if ((TileAtMap(this, tx, ty).flags & layout::kTileBuildingFootprint) != 0) {
                    WearPath(static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty));
                }
            }
        }
    }
    return changed;
}

// 0x548340: Spells 0..3: change the land around a spot (dry a swamp, melt snow, turn land into desert, green a desert).
void CGameData::SpellTransformLand(std::uint32_t player, std::int32_t x, std::int32_t y, std::uint32_t spell) {
    if (!HasManaForSpell(player, spell)) {
        return;
    }
    if (TransformTerrainAround(spell, x, y)) {
        this->PayForSpell(player, spell);
    }
}

// 0x548fb0: Spell 4: puts stones on free land around a spot.
void CGameData::SpellCreateStones(std::uint32_t player, std::int32_t x, std::int32_t y) {
    constexpr std::uint32_t kSpell = Value(Spell::CreateStones);
    if (!HasManaForSpell(player, kSpell)) {
        return;
    }
    bool placed = false;
    for (std::int32_t i = 0; i < g_spellRingCounts[kSpell]; ++i) {
        const MapOffset& o = offsets[i];
        if ((Random() & 0xffff) >= kStoneChance) {
            continue;
        }
        const std::int32_t tx = o.dx + x;
        const std::int32_t ty = o.dy + y;
        if (!OnMap(this, tx, ty)) {
            continue;
        }
        Tile& tile = tiles[tx][ty];
        // 0x549047: the tile and its neighbours on the map must be land for stones.
        bool blocked = !IsTransformableTerrain(kKindStones, tile.terrain);
        for (std::int32_t direction = 0; direction < kDirections; ++direction) {
            const auto nx = static_cast<std::int32_t>(
                NeighbourX(static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(direction)));
            const auto ny = static_cast<std::int32_t>(
                NeighbourY(static_cast<std::uint32_t>(ty), static_cast<std::uint32_t>(direction)));
            if (OnMap(this, nx, ny) && !IsTransformableTerrain(kKindStones, tiles[nx][ny].terrain)) {
                blocked = true;
            }
        }
        if (blocked) {
            continue;
        }
        // 0x5490ee: the first 19 ring offsets around it must be empty.
        for (std::int32_t k = 0; k < kStoneClearance; ++k) {
            const MapOffset& n = offsets[k];
            const std::int32_t nx = n.dx + tx;
            const std::int32_t ny = n.dy + ty;
            if (!OnMap(this, nx, ny)) {
                continue;
            }
            const Tile& other = tiles[nx][ny];
            if (other.object != 0 || other.settler != 0 || other.object_number != 0 ||
                (other.flags & kCreateStonesBlockingFlags) != 0) {
                blocked = true;
            }
        }
        if (blocked) {
            continue;
        }
        placed = true;
        const std::uint32_t r = Random() & 0xffff;
        tile.object = static_cast<std::uint8_t>(kObjectFirstStone + ((r * kStoneVariants) >> 16));
        BlockTile(static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty));
        for (std::int32_t direction = 0; direction < kDirections; ++direction) {
            const std::uint32_t nx = NeighbourX(static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(direction));
            const std::uint32_t ny = NeighbourY(static_cast<std::uint32_t>(ty), static_cast<std::uint32_t>(direction));
            BlockTile(nx, ny);
        }
        const std::uint32_t delay = EffectDelay();
        ShowPicture(this, g_gameTick + delay, kStoneSparkleTicks, static_cast<std::uint32_t>(tx),
                    static_cast<std::uint32_t>(ty), kStoneSparkleGraphics);
        PlaySoundAt(this, g_gameTick + delay, static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty),
                    kSpellSound);
    }
    if (placed) {
        this->PayForSpell(player, kSpell);
    }
}

namespace {

// SpellTreeCurse's neighbours up to two tiles away (tile steps).
constexpr std::int8_t kTreeCurseNeighbours[18][2] = {{1, 0},  {-1, 0},  {0, 1},   {0, -1},  {1, 1},  {-1, -1},
                                                     {2, 0},  {2, 1},   {2, 2},   {1, 2},   {0, 2},  {-1, 1},
                                                     {-2, 0}, {-2, -1}, {-2, -2}, {-1, -2}, {0, -2}, {1, -1}};

bool CanPlantCursedTree(CGameData* world, std::int32_t x, std::int32_t y) {
    const Tile& tile = world->tiles[x][y];
    if (tile.object != 0 || tile.object_number != 0 || tile.settler != 0 ||
        (tile.flags & kTreeCurseBlockingFlags) != 0) {
        return false;
    }
    // Unchecked reads, as in the original (near the edge they reach other world fields).
    const std::uint32_t base = TileOffset(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y));
    for (const auto& d : kTreeCurseNeighbours) {
        const std::uint32_t offset =
            base + static_cast<std::uint32_t>(d[0]) * kTileRowBytes + static_cast<std::uint32_t>(d[1]) * kTileBytes;
        if ((TileAtOffset(world, offset).flags & kTreeCurseNeighbourFlags) != 0) {
            return false;
        }
    }
    return (tile.terrain & kTerrainClassMask) == kTerrainClassGrass && tile.terrain != kTerrainWornPath;
}

}  // namespace

// 0x5492a0: Spell 30 ("TreeCurse"): plants young trees on free grass around a spot, probably to block an enemy's
// building land.
void CGameData::SpellTreeCurse(std::uint32_t player, std::int32_t x, std::int32_t y) {
    constexpr std::uint32_t kSpell = Value(Spell::TreeCurse);
    if (!HasManaForSpell(player, kSpell)) {
        return;
    }
    DebugLog(texts::kTreeCurseOffsets, g_spellRingCounts[kSpell]);
    std::uint32_t planted = 0;
    for (std::int32_t i = 0; i < g_spellRingCounts[kSpell]; ++i) {
        const MapOffset& o = offsets[i];
        const std::int32_t tx = o.dx + x;
        const std::int32_t ty = o.dy + y;
        if (!OnMap(this, tx, ty) || !CanPlantCursedTree(this, tx, ty)) {
            continue;
        }
        ++planted;
        tiles[tx][ty].object = kObjectSapling;
        BlockTile(static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty));
        PlaySoundAt(this, g_gameTick + EffectDelay(), static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty),
                    kSpellSound);
    }
    DebugLog(texts::kTreeCurseTreesSet, planted);
    if (planted != 0) {
        this->PayForSpell(player, kSpell);
    }
}

S3RE_METHOD(0x00548a10, CGameData::IsTransformableTerrain);
S3RE_METHOD(0x00548bb0, CGameData::NextTransformTerrain);
S3RE_METHOD(0x00548d50, CGameData::CanTerrainsBorder);
S3RE_METHOD(0x00548760, CGameData::SpreadTerrainTransform);
S3RE_METHOD(0x00548380, CGameData::TransformTerrainAround);
S3RE_METHOD(0x00548340, CGameData::SpellTransformLand);
S3RE_METHOD(0x00548fb0, CGameData::SpellCreateStones);
S3RE_METHOD(0x005492a0, CGameData::SpellTreeCurse);

}  // namespace s3re::game

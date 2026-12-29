// The spells that change the land (Volker\GodlyEvents.cpp): spells 0..3
// transform the terrain around a spot, spell 4 puts stones on free land,
// spell 30 (TreeCurse) plants trees. The terrain transform is also used by
// UpdateEnvironment for a burning tree (object 0xf4, kind 32).
//
// CGameData::SpellTransformLand (0x00548340): (player, x, y, spell) spells
//   0..3: HasManaForSpell; TransformTerrainAround(spell, x, y); paid if it
//   changed a tile. ret 0x10.
// CGameData::TransformTerrainAround (0x00548380): (kind, x, y) -> AL = a
//   tile changed. Builds a TerrainGrid (below) of side g_spellGridSides[kind]
//   (32) on its stack, placed around (x, y) and clamped to the map (signed;
//   on a map smaller than the grid the origin becomes negative and the grid
//   reaches before the map, as in the original). Per cell: the current
//   terrain, and whether it may change (IsTransformableTerrain; never on the
//   grid's border). Then for the first g_spellRingCounts[kind] ring offsets
//   around the centre whose cell may change, SpreadTerrainTransform. Then
//   every cell whose terrain changed is written back: redraw bit, bit 0x400
//   of seen_object cleared on the first 7 ring offsets' tiles (IsOnMap), and
//   per kind: 0 object cleared + UnblockTile, 1 UnblockTile, 2/3/32 object
//   cleared unless the tile is blocked or holds a stone (0x73..0x7f). Kind
//   3 finally calls WearPath on every grid tile of a building footprint.
//   The stack probe 0x61ff50 is the CRT's _chkstk (8 KB of locals); ours
//   gets the compiler's own. ret 0xc.
// CGameData::SpreadTerrainTransform (0x00548760): (grid, gx, gy): a flood
//   fill over the grid from (gx, gy) with the world's tile ring (world
//   +0xdfdc48, indices +0xe07888) as its queue: the start becomes the
//   kind's first terrain (NextTransformTerrain(0xff)); a neighbour (six
//   directions, NeighbourX/Y) whose terrain can't border the current cell's
//   (CanTerrainsBorder) and that may change becomes the next terrain of the
//   chain and is queued; one that may not change (or was already done and
//   still can't border) makes the whole fill fail, and the grid's terrain is
//   restored. Works on a copy of the may-change marks (2 = done); only the
//   start's mark in the grid is cleared. EAX not used. ret 0xc.
// CGameData::IsTransformableTerrain (0x00548a10): (kind, terrain) -> AL:
//   whether a kind may change this terrain (jump table 0x548b60 / index
//   bytes 0x548b80); EAX's upper bytes are the caller's. ret 8.
// CGameData::NextTransformTerrain (0x00548bb0): (grid, from, unused) -> AL:
//   the next terrain of the grid kind's chain after `from` (0xff = start),
//   0 if `from` isn't in it; the last terrain of kinds 0 and 1 is an
//   assertion ("HILFE", GodlyEvents.cpp lines 588 / 598). ret 0xc.
// CGameData::CanTerrainsBorder (0x00548d50): (grid, a, b) -> AL: whether
//   terrain b may lie next to a (a pure table, the grid is not read). ret 0xc.
// CGameData::SpellCreateStones (0x00548fb0): (player, x, y) spell 4: for
//   each of the first g_spellRingCounts[4] (500) ring offsets: Random() &
//   0xffff < 5000; then a tile on the map whose terrain and on-map
//   neighbours' terrains are all transformable by kind 4, and whose first 19
//   ring offsets' tiles are empty (no object, settler, building/pile, flags
//   0x0f), gets a stone 0x73 + (Random() & 0xffff) * 11 / 65536, is blocked
//   with its six neighbours (BlockTile), and gets two map effects (moving
//   0xd0030 and stationary 0x60) starting rand() % 8 ticks later (the CRT's
//   rand 0x61f802, not the simulation's Random). Paid if any stone was
//   placed. ret 0xc.
// CGameData::SpellTreeCurse (0x005492a0): (player, x, y) spell 30
//   ("EventTreeCurse"): DebugLog of the offset count, then for the first
//   g_spellRingCounts[30] (1000) ring offsets a tile on the map that is
//   empty (object, building/pile, settler, flags 0x0d), whose 18
//   neighbours up to two tiles away (read unchecked, as the original) have
//   neither flag 0x01 nor 0x08 and whose terrain is of class 0x10 but not
//   0x1c, gets object 0x54 (a young tree, see UpdateEnvironment), BlockTile
//   and a stationary map effect 0x60 starting rand() % 8 ticks later.
//   DebugLog of the count; paid if any. ret 0xc.
// thiscall (ECX = world).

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
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __cdecl Crt_rand();  // msvc6/crt_random.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// spells/godly_events.cpp
// spells/godly_events.cpp
// map/map.cpp
// map/map.cpp
// environment/map_effects.cpp
layout::MapEffect* __fastcall MapEffect_Make_543930(layout::MapEffect* self, std::uint32_t, std::uint32_t a0, std::uint32_t a1,
                                       std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
layout::MapEffect* __fastcall MapEffect_Make_543f70(layout::MapEffect* self, std::uint32_t, std::uint32_t a0, std::uint32_t a1,
                                       std::uint32_t a2);  // environment/map_effects.cpp
// environment/map_effects.cpp
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file,
                                            std::int32_t line);  // framework/win32_errors.cpp

namespace {

using layout::MapEffect;
using layout::MapEffectTable;
using layout::MapOffset;
using layout::Tile;
using U = std::uint32_t;

constexpr std::uintptr_t kCrtRand = 0x0061f802;  // the C runtime's rand()
constexpr std::uintptr_t kNeighbourX = 0x00503700;
constexpr std::uintptr_t kNeighbourY = 0x00503730;
constexpr std::uintptr_t kBlockTile = 0x0051b6f0;
constexpr std::uintptr_t kUnblockTile = 0x0051b770;
constexpr std::uintptr_t kWearPath = 0x0051b7f0;
constexpr std::uintptr_t kMakeStationary = 0x00543f70;
constexpr std::uintptr_t kMakeMoving = 0x00543930;
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;

constexpr std::uintptr_t kTransformTerrainAround = 0x00548380;
constexpr std::uintptr_t kSpreadTerrainTransform = 0x00548760;
constexpr std::uintptr_t kIsTransformableTerrain = 0x00548a10;
constexpr std::uintptr_t kNextTransformTerrain = 0x00548bb0;
constexpr std::uintptr_t kCanTerrainsBorder = 0x00548d50;

// The transform kinds: spells 0..3, and the ground around a burning tree.
constexpr U kKindSwamp = Value(Spell::Spell0);
constexpr U kKindSnow = Value(Spell::Spell1);
constexpr U kKindDesertify = Value(Spell::Spell2);
constexpr U kKindGreenDesert = Value(Spell::Spell3);
constexpr U kKindStones = Value(Spell::Spell4);   // only IsTransformableTerrain: where stones may lie
constexpr U kKindTreeCurse = Value(Spell::TreeCurse);  // only IsTransformableTerrain (TreeCurse checks inline)
constexpr U kKindBurntGround = 32;                // UpdateEnvironment, burning tree 0xf4

constexpr U kChainStart = 0xff;  // NextTransformTerrain's "from" for the fill's start

}  // namespace

// The grid of TransformTerrainAround, on its stack; SpreadTerrainTransform
// gets a pointer to it.
constexpr std::int32_t kGridStride = 64;
struct TerrainGrid {
    U kind;                                         // 0x0000
    std::int32_t x0, y0;                            // 0x0004 map position of cell (0, 0)
    std::int32_t cx, cy;                            // 0x000c the centre's cell
    std::int32_t side;                              // 0x0014 cells per row and column (at most 64)
    std::uint8_t can_change[kGridStride][kGridStride];  // 0x0018 [gx][gy] 1 = may change, 0 = not (border)
    std::uint8_t terrain[kGridStride][kGridStride];     // 0x1018 [gx][gy] the new terrain
};

// Defined below; the helpers above them call them through S3RE_CALL.
U __fastcall CGameData_IsTransformableTerrain(CGameData* world, void*, U kind, U terrain);
U __fastcall CGameData_NextTransformTerrain(CGameData* world, void*, const TerrainGrid* grid, U from, U to);
U __fastcall CGameData_CanTerrainsBorder(CGameData* world, void*, const TerrainGrid* grid, U a, U b);
void __fastcall CGameData_SpreadTerrainTransform(CGameData* world, void*, TerrainGrid* grid, U gx, U gy);

namespace {
static_assert(sizeof(TerrainGrid) == 0x2018);
static_assert(offsetof(TerrainGrid, side) == 0x14);
static_assert(offsetof(TerrainGrid, can_change) == 0x18);
static_assert(offsetof(TerrainGrid, terrain) == 0x1018);

// SpreadTerrainTransform's marks (its copy of can_change).
constexpr std::uint8_t kMarkFixed = 0;
constexpr std::uint8_t kMarkOpen = 1;
constexpr std::uint8_t kMarkDone = 2;

constexpr U kTileRingSize = 10000;
constexpr std::int32_t kDirections = 6;
constexpr std::int32_t kSeenRingOffsets = 7;    // tiles whose seen_object loses bit 0x400
constexpr std::uint16_t kSeenWornPath = 0x400;  // seen_object: worn path (re/structs.md)

// CreateStones places one of the 11 largest stones (Tile::object 0x73..0x7d).
constexpr U kStoneVariants = 11;

constexpr std::uint8_t kCreateStonesBlockingFlags = 0x0f;  // Tile::flags
constexpr std::uint8_t kTreeCurseBlockingFlags = 0x0d;
constexpr std::uint8_t kTreeCurseNeighbourFlags = layout::kTileBlocked | layout::kTileBuildingFootprint;

constexpr U kStoneChance = 5000;      // of 65536, per ring offset
constexpr std::int32_t kStoneClearance = 19;  // ring offsets that must be empty
constexpr U kEffectDelays = 8;        // rand() % 8 ticks
constexpr U kStoneSparkleA0 = 12;
constexpr U kStoneSparkleGraphics = 0xd0030;  // raw-ok: graphics id (file 0xd, image 0x30), not an offset
constexpr U kSpellFlashKind = 0x60;

// GodlyEvents.cpp lines of the assertions in NextTransformTerrain.
constexpr std::int32_t kSwampChainEndLine = 588;  // 0x24c
constexpr std::int32_t kSnowChainEndLine = 598;   // 0x256

bool IsOneOf(U value, std::initializer_list<U> values) {
    for (const U v : values) {
        if (value == v) {
            return true;
        }
    }
    return false;
}

bool HasMana(CGameData* world, U player, U spell) {
    return (world->HasManaForSpell(player, spell) & 0xff) != 0;
}

void Pay(CGameData* world, U player, U spell) {
    world->PayForSpell(player, spell);
}

U Random(CGameData* world) {
    return world->Random();
}

// (The original also passes the world in ECX; NeighbourX/Y don't use it.)
U NeighbourXOf(U x, U direction) { return S3RE_CALL(kNeighbourX, NeighbourX)(x, direction); }

U NeighbourYOf(U y, U direction) { return S3RE_CALL(kNeighbourY, NeighbourY)(y, direction); }

bool OnMap(const CGameData* world, std::int32_t x, std::int32_t y) {
    const auto size = static_cast<std::int32_t>(world->map_size);
    return x >= 0 && x < size && y >= 0 && y < size;
}

// The tile at map (x, y) by the original's 32-bit address arithmetic (the
// grid may reach before the map on maps smaller than it).
Tile& TileAtMap(CGameData* world, std::int32_t x, std::int32_t y) {
    return TileAtOffset(world, TileOffset(static_cast<U>(x), static_cast<U>(y)));
}

bool IsTransformable(CGameData* world, U kind, std::uint8_t terrain) {
    return (world->IsTransformableTerrain(kind, terrain) & 0xff) != 0;
}

std::uint8_t NextTerrain(CGameData* world, TerrainGrid* grid, U from, U to) {
    return static_cast<std::uint8_t>(world->NextTransformTerrain(grid, from, to));
}

bool CanBorder(CGameData* world, TerrainGrid* grid, std::uint8_t a, std::uint8_t b) {
    return (world->CanTerrainsBorder(grid, a, b) & 0xff) != 0;
}

// Two map effects of a spell at (x, y), starting `delay` ticks from now
// (SpellCreateStones: moving + stationary; SpellTreeCurse: stationary).
void AddMovingEffect(CGameData* world, U x, U y, U delay, U a0, U graphics) {
    const U sy = world->TileScreenY(x, y);
    const U sx = world->TileScreenX(x, y);
    MapEffect effect;
    const std::uint32_t tick = g_gameTick + delay;
    S3RE_CALL(kMakeMoving, MapEffect_Make_543930)(&effect, tick, a0, sx, sy, x, y, graphics);
    world->map_effects.Add(&effect);
}

void AddStationaryEffect(CGameData* world, U x, U y, U delay, U kind) {
    const U sy = world->TileScreenY(x, y);
    const U sx = world->TileScreenX(x, y);
    MapEffect effect;
    const std::uint32_t tick = g_gameTick + delay;
    S3RE_CALL(kMakeStationary, MapEffect_Make_543f70)(&effect, tick, sx, sy, kind);
    world->map_effects.Add(&effect);
}

// rand() % 8 with C's signed remainder (rand() is never negative).
U EffectDelay() {
    // Crt_rand returns the dword unsigned; the remainder is the original's signed one.
    return static_cast<U>(static_cast<int>(S3RE_CALL(kCrtRand, msvc6::Crt_rand)()) % static_cast<int>(kEffectDelays));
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

// Purpose: Tells whether a land-changing spell (or the fire of a burning
// tree) may change a tile of this terrain.
U __fastcall CGameData_IsTransformableTerrain(CGameData*, void*, U kind, U terrain) {
    // 0x548a10, jump table 0x548b60 by kind.
    switch (kind) {
    case kKindSwamp:
        return IsOneOf(terrain, {kTerrainClassSwamp, kTerrainSwampEdge, kTerrainSwampyGrass});
    case kKindSnow:
        return IsOneOf(terrain, {kTerrainClassSnow, kTerrainSnowEdge, kTerrainSnowyMountain});
    case kKindDesertify:
        return IsOneOf(terrain, {kTerrainGrass, kTerrainGrass18, kTerrainGrass19, kTerrainDesertEdge,
                                 kTerrainDesertGrass, kTerrainGrass24, kTerrainWornPath, kTerrainField});
    case kKindGreenDesert:
        return IsOneOf(terrain, {kTerrainClassDesert, kTerrainDesertEdge, kTerrainDesertGrass});
    case kKindStones:
        return IsOneOf(terrain, {kTerrainGrass, kTerrainGrass18, kTerrainGrass19, kTerrainDesertEdge,
                                 kTerrainDesertGrass, kTerrainGrass24, kTerrainWornPath, kTerrainClassDesert});
    case kKindTreeCurse:
        return (terrain & kTerrainClassMask) == kTerrainClassGrass && terrain != kTerrainWornPath;
    case kKindBurntGround:
        return IsOneOf(terrain, {kTerrainGrass, kTerrainGrass18, kTerrainGrass19, kTerrainGrass24,
                                 kTerrainMuddyGrass, kTerrainMudEdge});
    default:
        return 0;
    }
}

// Purpose: The terrain a tile gets when the transform reaches it from a
// tile of terrain `from`: each kind changes the land along a chain (e.g.
// swamp: grass in the middle, then grass-swamp edges).
U __fastcall CGameData_NextTransformTerrain(CGameData*, void*, const TerrainGrid* grid, U from, U) {
    // 0x548bb0, jump table 0x548d0c by kind. Each chain: start, then the
    // terrain after each element; 0 for anything else.
    struct Chain {
        U start;
        U steps[3][2];
        std::int32_t assert_line;  // the last element is an assertion (0: none)
        U last;
    };
    static constexpr Chain kSwamp = {
        kTerrainGrass,
        {{kTerrainGrass, kTerrainSwampyGrass}, {kTerrainSwampyGrass, kTerrainSwampEdge}, {0, 0}},
        kSwampChainEndLine, kTerrainSwampEdge};
    static constexpr Chain kSnow = {
        kTerrainClassMountain,
        {{kTerrainClassMountain, kTerrainSnowyMountain}, {kTerrainSnowyMountain, kTerrainSnowEdge}, {0, 0}},
        kSnowChainEndLine, kTerrainSnowEdge};
    static constexpr Chain kDesertify = {
        kTerrainClassDesert,
        {{kTerrainClassDesert, kTerrainDesertEdge},
         {kTerrainDesertEdge, kTerrainDesertGrass},
         {kTerrainDesertGrass, kTerrainGrass}},
        0, 0};
    static constexpr Chain kGreenDesert = {
        kTerrainGrass,
        {{kTerrainGrass, kTerrainDesertGrass}, {kTerrainDesertGrass, kTerrainDesertEdge}, {0, 0}},
        0, 0};
    static constexpr Chain kBurntGround = {
        kTerrainClassMud,
        {{kTerrainClassMud, kTerrainMudEdge},
         {kTerrainMudEdge, kTerrainMuddyGrass},
         {kTerrainMuddyGrass, kTerrainGrass}},
        0, 0};
    const Chain* chain = nullptr;
    switch (grid->kind) {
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
        S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
            texts::kHelp.c_str(), texts::kGodlyEventsFile.c_str(), chain->assert_line);
    }
    return 0;
}

// Purpose: Tells whether a tile of terrain b may lie next to one of terrain
// a, so that the transform needs no edge between them.
U __fastcall CGameData_CanTerrainsBorder(CGameData*, void*, const TerrainGrid*, U a, U b) {
    // 0x548d50.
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
    default: return 0;
    }
}

// Purpose: Spreads a terrain transform from one grid cell: the cell gets the
// kind's main terrain and the land around it changes outwards as far as it
// can, with edge terrains in between; if it would reach land that may not
// change, the whole spread is undone.
void __fastcall CGameData_SpreadTerrainTransform(CGameData* world, void*, TerrainGrid* grid, U gx, U gy) {
    const std::size_t bytes = static_cast<U>(grid->side) * kGridStride;
    std::uint8_t marks[kGridStride * kGridStride];
    std::uint8_t savedTerrain[kGridStride * kGridStride];
    std::memcpy(marks, grid->can_change, bytes);
    std::memcpy(savedTerrain, grid->terrain, bytes);
    std::uint8_t* const terrain = &grid->terrain[0][0];
    bool failed = false;

    layout::TilePosition* const ring = world->tile_ring;
    layout::Ring1000Indices& index = world->tile_ring_index;
    ring[0].x = static_cast<std::uint16_t>(gx);
    index.read = 0;
    index.write = 1;
    ring[0].y = static_cast<std::uint16_t>(gy);
    const U start = gx * kGridStride + gy;
    terrain[start] = NextTerrain(world, grid, kChainStart, kChainStart);
    marks[start] = kMarkDone;
    (&grid->can_change[0][0])[start] = 0;

    while (index.read != index.write) {
        const U cx = ring[index.read].x;
        const U cy = ring[index.read].y;
        const U current = cx * kGridStride + cy;
        for (std::int32_t direction = 0; direction < kDirections; ++direction) {
            const U nx = NeighbourXOf(cx, static_cast<U>(direction));
            const U ny = NeighbourYOf(cy, static_cast<U>(direction));
            const U next = nx * kGridStride + ny;
            std::uint8_t& mark = marks[next];
            // A done neighbour that can't border this cell spoils the fill
            // (0x54889c; the original then asks CanTerrainsBorder again).
            if (mark == kMarkDone && !CanBorder(world, grid, terrain[current], terrain[next])) {
                failed = true;
                continue;
            }
            if (CanBorder(world, grid, terrain[current], terrain[next])) {
                continue;
            }
            if (mark == kMarkFixed) {
                failed = true;
                continue;
            }
            if (mark != kMarkOpen) {
                continue;
            }
            terrain[next] = NextTerrain(world, grid, terrain[current], terrain[next]);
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

// Purpose: Changes the terrain around a spot (a land spell, or the ground
// around a burning tree): returns whether any tile changed.
U __fastcall CGameData_TransformTerrainAround(CGameData* world, void*, U kind, std::int32_t x, std::int32_t y) {
    TerrainGrid grid;
    grid.kind = kind;
    const std::int32_t side = g_spellGridSides[kind];
    const std::int32_t half = side / 2;
    const std::int32_t limit = static_cast<std::int32_t>(world->map_size) - side;
    grid.side = side;
    grid.x0 = GridOrigin(x, half, limit);
    grid.y0 = GridOrigin(y, half, limit);
    grid.cx = x - grid.x0;
    grid.cy = y - grid.y0;

    // 0x548434: the cells; the border never changes.
    for (std::int32_t gx = 0; gx < grid.side; ++gx) {
        for (std::int32_t gy = 0; gy < grid.side; ++gy) {
            const std::uint8_t terrain = TileAtMap(world, grid.x0 + gx, grid.y0 + gy).terrain;
            grid.terrain[gx][gy] = terrain;
            const bool border = gx == 0 || gx == grid.side - 1 || gy == 0 || gy == grid.side - 1;
            grid.can_change[gx][gy] = border ? 0 : static_cast<std::uint8_t>(IsTransformable(world, kind, terrain));
        }
    }

    // 0x5484c6: spread from the ring offsets around the centre (the count is
    // re-read every step, as in the original).
    for (std::int32_t i = 0; i < g_spellRingCounts[kind]; ++i) {
        const MapOffset& o = world->offsets[i];
        const std::int32_t gx = o.dx + grid.cx;
        const std::int32_t gy = o.dy + grid.cy;
        if (gx >= 0 && gx < grid.side && gy >= 0 && gy < grid.side && grid.can_change[gx][gy] != 0) {
            world->SpreadTerrainTransform(&grid, static_cast<U>(gx), static_cast<U>(gy));
        }
    }

    // 0x548537: write the changed cells back.
    bool changed = false;
    for (std::int32_t gx = 0; gx < grid.side; ++gx) {
        for (std::int32_t gy = 0; gy < grid.side; ++gy) {
            const std::int32_t tx = grid.x0 + gx;
            const std::int32_t ty = grid.y0 + gy;
            Tile& tile = TileAtMap(world, tx, ty);
            if (tile.terrain == grid.terrain[gx][gy]) {
                continue;
            }
            tile.terrain = grid.terrain[gx][gy];
            changed = true;
            tile.draw_flags |= layout::kTileDrawRedraw;
            for (std::int32_t k = 0; k < kSeenRingOffsets; ++k) {
                const MapOffset& o = world->offsets[k];
                const U nx = static_cast<U>(o.dx + gx + grid.x0);
                const U ny = static_cast<U>(o.dy + gy + grid.y0);
                if (world->IsOnMap(nx, ny) != 0) {
                    TileAtOffset(world, TileOffset(nx, ny)).seen_object &= static_cast<std::uint16_t>(~kSeenWornPath);
                }
            }
            if (kind == kKindSwamp) {
                tile.object = 0;
                world->UnblockTile(static_cast<U>(tx), static_cast<U>(ty));
            } else if (kind == kKindSnow) {
                world->UnblockTile(static_cast<U>(tx), static_cast<U>(ty));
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
                if ((TileAtMap(world, tx, ty).flags & layout::kTileBuildingFootprint) != 0) {
                    world->WearPath(static_cast<U>(tx), static_cast<U>(ty));
                }
            }
        }
    }
    return changed ? 1 : 0;
}

// Purpose: Spells 0..3: change the land around a spot (dry a swamp, melt
// snow, turn land into desert, green a desert).
void __fastcall CGameData_SpellTransformLand(CGameData* world, void*, U player, std::int32_t x, std::int32_t y, U spell) {
    if (!HasMana(world, player, spell)) {
        return;
    }
    const U changed = world->TransformTerrainAround(spell, static_cast<U>(x), static_cast<U>(y));
    if ((changed & 0xff) != 0) {
        Pay(world, player, spell);
    }
}

// Purpose: Spell 4: puts stones on free land around a spot.
void __fastcall CGameData_SpellCreateStones(CGameData* world, void*, U player, std::int32_t x, std::int32_t y) {
    constexpr U kSpell = Value(Spell::Spell4);
    if (!HasMana(world, player, kSpell)) {
        return;
    }
    bool placed = false;
    for (std::int32_t i = 0; i < g_spellRingCounts[kSpell]; ++i) {
        const MapOffset& o = world->offsets[i];
        if ((Random(world) & 0xffff) >= kStoneChance) {
            continue;
        }
        const std::int32_t tx = o.dx + x;
        const std::int32_t ty = o.dy + y;
        if (!OnMap(world, tx, ty)) {
            continue;
        }
        Tile& tile = world->tiles[tx][ty];
        // 0x549047: the tile and its neighbours on the map must be land for stones.
        bool blocked = !IsTransformable(world, kKindStones, tile.terrain);
        for (std::int32_t direction = 0; direction < kDirections; ++direction) {
            const auto nx =
                static_cast<std::int32_t>(NeighbourXOf(static_cast<U>(tx), static_cast<U>(direction)));
            const auto ny =
                static_cast<std::int32_t>(NeighbourYOf(static_cast<U>(ty), static_cast<U>(direction)));
            if (OnMap(world, nx, ny) && !IsTransformable(world, kKindStones, world->tiles[nx][ny].terrain)) {
                blocked = true;
            }
        }
        if (blocked) {
            continue;
        }
        // 0x5490ee: the first 19 ring offsets around it must be empty.
        for (std::int32_t k = 0; k < kStoneClearance; ++k) {
            const MapOffset& n = world->offsets[k];
            const std::int32_t nx = n.dx + tx;
            const std::int32_t ny = n.dy + ty;
            if (!OnMap(world, nx, ny)) {
                continue;
            }
            const Tile& other = world->tiles[nx][ny];
            if (other.object != 0 || other.settler != 0 || other.object_number != 0 ||
                (other.flags & kCreateStonesBlockingFlags) != 0) {
                blocked = true;
            }
        }
        if (blocked) {
            continue;
        }
        placed = true;
        const U r = Random(world) & 0xffff;
        tile.object = static_cast<std::uint8_t>(kObjectFirstStone + ((r * kStoneVariants) >> 16));
        world->BlockTile(static_cast<U>(tx), static_cast<U>(ty));
        for (std::int32_t direction = 0; direction < kDirections; ++direction) {
            const U nx = NeighbourXOf(static_cast<U>(tx), static_cast<U>(direction));
            const U ny = NeighbourYOf(static_cast<U>(ty), static_cast<U>(direction));
            world->BlockTile(nx, ny);
        }
        const U delay = EffectDelay();
        AddMovingEffect(world, static_cast<U>(tx), static_cast<U>(ty), delay, kStoneSparkleA0, kStoneSparkleGraphics);
        AddStationaryEffect(world, static_cast<U>(tx), static_cast<U>(ty), delay, kSpellFlashKind);
    }
    if (placed) {
        Pay(world, player, kSpell);
    }
}

namespace {

// SpellTreeCurse's neighbours up to two tiles away (tile steps in the
// order of the original's tests at 0x549374..0x549451).
constexpr std::int8_t kTreeCurseNeighbours[18][2] = {
    {1, 0},  {-1, 0}, {0, 1},  {0, -1}, {1, 1},   {-1, -1}, {2, 0},  {2, 1},  {2, 2},
    {1, 2},  {0, 2},  {-1, 1}, {-2, 0}, {-2, -1}, {-2, -2}, {-1, -2}, {0, -2}, {1, -1}};

bool CanPlantCursedTree(CGameData* world, std::int32_t x, std::int32_t y) {
    const Tile& tile = world->tiles[x][y];
    if (tile.object != 0 || tile.object_number != 0 || tile.settler != 0 ||
        (tile.flags & kTreeCurseBlockingFlags) != 0) {
        return false;
    }
    // Unchecked reads, as in the original (near the edge they reach other
    // world fields).
    const U base = TileOffset(static_cast<U>(x), static_cast<U>(y));
    for (const auto& d : kTreeCurseNeighbours) {
        const U offset = base + static_cast<U>(d[0]) * kTileRowBytes + static_cast<U>(d[1]) * kTileBytes;
        if ((TileAtOffset(world, offset).flags & kTreeCurseNeighbourFlags) != 0) {
            return false;
        }
    }
    return (tile.terrain & kTerrainClassMask) == kTerrainClassGrass && tile.terrain != kTerrainWornPath;
}

}  // namespace

// Purpose: Spell 30 ("TreeCurse"): plants young trees on free grass around a
// spot, probably to block an enemy's building land.
void __fastcall CGameData_SpellTreeCurse(CGameData* world, void*, U player, std::int32_t x, std::int32_t y) {
    constexpr U kSpell = Value(Spell::TreeCurse);
    if (!HasMana(world, player, kSpell)) {
        return;
    }
    GameDebugLog(texts::kTreeCurseOffsets, g_spellRingCounts[kSpell]);
    U planted = 0;
    for (std::int32_t i = 0; i < g_spellRingCounts[kSpell]; ++i) {
        const MapOffset& o = world->offsets[i];
        const std::int32_t tx = o.dx + x;
        const std::int32_t ty = o.dy + y;
        if (!OnMap(world, tx, ty) || !CanPlantCursedTree(world, tx, ty)) {
            continue;
        }
        ++planted;
        world->tiles[tx][ty].object = kObjectSapling;
        world->BlockTile(static_cast<U>(tx), static_cast<U>(ty));
        AddStationaryEffect(world, static_cast<U>(tx), static_cast<U>(ty), EffectDelay(), kSpellFlashKind);
    }
    GameDebugLog(texts::kTreeCurseTreesSet, planted);
    if (planted != 0) {
        Pay(world, player, kSpell);
    }
}

using GridTerrainFn = U(__fastcall*)(CGameData*, void*, const TerrainGrid* grid, U a, U b);
using SpreadFn = U(__fastcall*)(CGameData*, void*, TerrainGrid* grid, U gx, U gy);
using TransformLandFn = void(__fastcall*)(CGameData*, void*, U player, std::int32_t x, std::int32_t y, U spell);
using LandSpellFn = void(__fastcall*)(CGameData*, void*, U player, std::int32_t x, std::int32_t y);

using KindTerrainFn = decltype(&CGameData_IsTransformableTerrain);
S3RE_HOOK(0x00548a10, CGameData_IsTransformableTerrain, KindTerrainFn, Original_CGameData_IsTransformableTerrain,
          CGameData_IsTransformableTerrain);
S3RE_HOOK(0x00548bb0, CGameData_NextTransformTerrain, decltype(&CGameData_NextTransformTerrain), Original_CGameData_NextTransformTerrain,
          CGameData_NextTransformTerrain);
S3RE_HOOK(0x00548d50, CGameData_CanTerrainsBorder, decltype(&CGameData_CanTerrainsBorder), Original_CGameData_CanTerrainsBorder,
          CGameData_CanTerrainsBorder);
S3RE_HOOK(0x00548760, CGameData_SpreadTerrainTransform, decltype(&CGameData_SpreadTerrainTransform), Original_CGameData_SpreadTerrainTransform,
          CGameData_SpreadTerrainTransform);
using TransformFn = decltype(&CGameData_TransformTerrainAround);
S3RE_HOOK(0x00548380, CGameData_TransformTerrainAround, TransformFn, Original_CGameData_TransformTerrainAround,
          CGameData_TransformTerrainAround);
S3RE_HOOK(0x00548340, CGameData_SpellTransformLand, decltype(&CGameData_SpellTransformLand), Original_CGameData_SpellTransformLand,
          CGameData_SpellTransformLand);
S3RE_HOOK(0x00548fb0, CGameData_SpellCreateStones, decltype(&CGameData_SpellCreateStones), Original_CGameData_SpellCreateStones,
          CGameData_SpellCreateStones);
S3RE_HOOK(0x005492a0, CGameData_SpellTreeCurse, decltype(&CGameData_SpellTreeCurse), Original_CGameData_SpellTreeCurse,
          CGameData_SpellTreeCurse);

}  // namespace s3re::game

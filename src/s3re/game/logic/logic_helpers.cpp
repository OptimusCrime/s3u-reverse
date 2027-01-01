// Simulation helpers that fit no other file: worn paths, a flood fill step, settler animations, settler groups.

#include "game/logic/logic_thread_layout.h"
#include "game/enums/objects.h"
#include "game/enums/races.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/raw.h"
#include "game/settlers/settler_groups.h"
#include "game/tables.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using layout::Settler;
using layout::Tile;

constexpr std::uint32_t kTileRingEntries = 10000;
constexpr std::uint32_t kGroups = SettlerGroups::kGroups;

// A new worn path's traffic counter grows by this (it was 12 when WearPath was called).
constexpr std::uint8_t kWornPathTraffic = 9;

bool IsGrassVariant(std::uint8_t terrain) {
    return terrain == kTerrainGrass18 || terrain == kTerrainGrass19 || terrain == kTerrainGrass24;
}

bool IsMountain(std::uint8_t terrain) { return (terrain & kTerrainClassMask) == kTerrainClassMountain; }

// Tile index deltas (x * 0x300 + y) of the neighbours, in the order they are looked at.
constexpr std::int32_t kRing6[6] = {0x300, -0x300, 1, -1, 0x301, -0x301};
constexpr std::int32_t kRadius2[18] = {0x300, -0x300, 1,      -1,     0x301,  -0x301, 0x600,  0x601, 0x602,
                                       0x302, 2,      -0x2ff, -0x600, -0x601, -0x602, -0x302, -2,    0x2ff};

// The tile `delta` tile indices from the tile at byte offset `centre` (may lie outside the map).
Tile& TileNear(CGameData* world, std::uint32_t centre, std::int32_t delta) {
    return TileAtOffset(world, centre + static_cast<std::uint32_t>(delta * static_cast<std::int32_t>(kTileBytes)));
}

}  // namespace

S3RE_METHOD(0x0051b7f0, CGameData::WearPath);

// Turns a much-walked grass tile (its traffic counter reached 12) into a worn path (which decays back to grass in
// UpdateEnvironment) if its neighbours are grass or path, smoothing grass variants around it.
void CGameData::WearPath(std::uint32_t x, std::uint32_t y) {
    const std::uint32_t centre = TileOffset(x, y);
    Tile& tile = TileAtOffset(this, centre);
    const std::uint8_t terrain = tile.terrain;
    if (terrain != kTerrainGrass && !IsGrassVariant(terrain)) {
        return;
    }
    // The six neighbours: variants become grass, anything but grass or path
    // stops the walk (the changes made so far stay).
    for (const std::int32_t delta : kRing6) {
        Tile& neighbour = TileNear(this, centre, delta);
        const std::uint8_t value = neighbour.terrain;
        if (IsGrassVariant(value)) {
            neighbour.terrain = kTerrainGrass;
            neighbour.draw_flags |= layout::kTileDrawRedraw;
        } else if (value != kTerrainGrass && value != kTerrainWornPath) {
            return;
        }
    }
    tile.terrain = kTerrainWornPath;
    tile.draw_flags |= layout::kTileDrawRedraw;
    tile.traffic = static_cast<std::uint8_t>(tile.traffic + kWornPathTraffic);
}

S3RE_METHOD(0x0051d000, CGameData::QueueMarkedTileWithRoom);

// One step of a flood fill over marked tiles that only spreads to places with room: no blocked tile and no mountain
// within two steps (probably to find space for something large).
void CGameData::QueueMarkedTileWithRoom(std::uint32_t x, std::uint32_t y) {
    const std::uint32_t centre = TileOffset(x, y);
    Tile& tile = TileAtOffset(this, centre);
    const std::uint8_t flags = tile.flags;
    if ((flags & layout::kTileFloodMark) == 0 || (flags & layout::kTileBlocked) != 0) {
        return;
    }
    for (const std::int32_t delta : kRadius2) {
        if ((TileNear(this, centre, delta).flags & layout::kTileBlocked) != 0) {
            return;
        }
    }
    if (IsMountain(tile.terrain)) {
        return;
    }
    for (const std::int32_t delta : kRadius2) {
        if (IsMountain(TileNear(this, centre, delta).terrain)) {
            return;
        }
    }
    std::uint32_t& index = tile_ring_index.write;
    tile_ring[index].x = static_cast<std::uint16_t>(x);
    tile_ring[index].y = static_cast<std::uint16_t>(y);
    tile.flags &= static_cast<std::uint8_t>(~layout::kTileFloodMark);
    const std::uint32_t next = index + 1;
    index = next == kTileRingEntries ? 0 : next;
}

S3RE_METHOD(0x0050e2c0, CGameData::SetSettlerAnimation);

// Gives a settler the animation of a kind of activity for its race (graphics id and frame count, probably walking,
// carrying, working...).
void CGameData::SetSettlerAnimation(std::uint32_t settler, std::uint32_t kind) {
    Settler& record = settlers[settler];
    const std::uint32_t entry = Value(record.race) + kind * kRaces;  // one id per kind and race
    record.animation = g_settlerAnimations[entry];
    record.counter = static_cast<std::uint16_t>(g_gfxData.get()->SequenceFrameCount(g_settlerAnimations[entry]) - 1);
}

S3RE_METHOD(0x005428e0, CLogicThread::RemoveSettlerFromGroups);

// Takes a settler out of the player's numbered settler groups (the selection groups), except the given one (nothing at
// all for group 0). The entry that moves into the freed place is not looked at again.
void CLogicThread::RemoveSettlerFromGroups(std::uint32_t settler, std::uint32_t group) {
    if (group == 0) {
        return;
    }
    SettlerGroups& groups = GlobalSettlerGroups();
    for (std::uint32_t g = 0; g < kGroups; ++g) {
        if (g == group) {
            continue;
        }
        std::uint16_t& count = groups.counts[g];
        std::uint16_t* list = groups.lists[g];
        for (std::uint32_t k = 0; k < count; ++k) {
            if (list[k] != settler) {
                continue;
            }
            for (std::uint32_t m = k; m + 1 < count; ++m) {
                list[m] = list[m + 1];
            }
            --count;
        }
    }
}

}  // namespace s3re::game

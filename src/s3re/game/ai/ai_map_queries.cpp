// The computer players' map and world queries (Rainer\CompMapWorkerAgent.cpp and CompHouseReq.cpp;
// re/computer_players.md). They read the world through g_aiWorld or g_aiMapWorld and check positions against the AI's map
// size (16-bit compares).

#include "game/ai/ai_helpers.h"
#include "game/ai/ai_map_queries.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kMapRowTiles;
using layout::kPlayers;
using layout::Tile;

namespace {

constexpr std::uint16_t kNone = 0xffff;
constexpr std::uint32_t kWalkSearchSteps = 16;

// Landscape objects (Tile::object, re/structs.md).
constexpr std::uint8_t kFirstTree = 0x44;
constexpr std::uint8_t kLastTree = 0x53;
constexpr std::uint8_t kFirstStone = 0x73;       // the largest stone (12 units)
constexpr std::uint8_t kLastStone = 0x7e;        // the smallest (1 unit)
constexpr std::uint32_t kStoneUnitsBase = 0x7f;  // units = 0x7f - object

constexpr std::uint8_t kResourceAmountMask = 0x0f;
constexpr std::uint8_t kResourceKindMask = 0xf0;

// The map offsets whose distance is the territory radius per military building.
constexpr std::size_t kSmallTowerOffsets = 3500;
constexpr std::size_t kLargeTowerOffsets = 4000;
constexpr std::size_t kCastleOffsets = 5000;

// The kinds of site.
enum class SiteKind : std::uint8_t {
    Ordinary = 1,
    Storehouse = 2,
    Military = 3,
    Mine = 4,
    Field = 5,
};

std::uint32_t TileIndex(std::uint16_t x, std::uint16_t y) { return x * kMapRowTiles + y; }

bool OnAiMap(std::uint16_t x, std::uint16_t y) { return x < g_aiMapSizeX && y < g_aiMapSizeY; }

const Tile& AiTile(std::uint16_t x, std::uint16_t y) { return g_aiWorld.get()->tiles[x][y]; }

// The upper half the original leaves in EAX after addressing a tile's
// area word through world + (index + 0x44d9) * 24.
std::uint32_t AreaAddressHigh(std::uint16_t x, std::uint16_t y) {
    constexpr std::uint32_t kAreaWordIndex =
        (offsetof(CGameData, tiles) + offsetof(Tile, area)) / sizeof(Tile);  // 0x44d9
    return (TileIndex(x, y) + kAreaWordIndex) & 0xffff0000u;
}

std::uint32_t AreaOfTile(std::uint16_t x, std::uint16_t y) {
    if (!OnAiMap(x, y)) {
        return kNone;  // AX only (the upper half is the caller's)
    }
    return AreaAddressHigh(x, y) | AiTile(x, y).area;
}

}  // namespace

std::uint32_t AI_BuildingAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t AI_AreaAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t AI_BuildingRecordArea(const layout::Building* building);
std::uint32_t AI_WalkRegionAlongRow(std::uint32_t x, std::uint32_t y);
std::uint32_t AI_StoneAmountAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t AI_IsTreeAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t AI_ResourceAmountAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t AI_ResourceKindAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t AI_TerritoryRadius(const std::uint16_t* type);

void AI_TakeBestCandidate(std::uint32_t type);
std::uint32_t AI_CountSitesInArea(const std::uint8_t* player, const std::uint16_t* area);
std::uint32_t AI_CountAreaSettlersOfType(const std::uint8_t* type, const std::uint16_t* area);
std::uint32_t AI_TeamHasActivePlayer(std::uint32_t player);

S3RE_FUNCTION(0x00599510, AI_BuildingAt);
S3RE_FUNCTION(0x005995c0, AI_AreaAt);
S3RE_FUNCTION(0x00599670, AI_BuildingRecordArea);
S3RE_FUNCTION(0x00599870, AI_WalkRegionAlongRow);
S3RE_FUNCTION(0x00599910, AI_StoneAmountAt);
S3RE_FUNCTION(0x00599950, AI_IsTreeAt);
S3RE_FUNCTION(0x00599990, AI_ResourceAmountAt);
S3RE_FUNCTION(0x005999e0, AI_ResourceKindAt);
S3RE_FUNCTION(0x0058ed30, AI_TerritoryRadius);
S3RE_FUNCTION(0x0058ed70, AI_SiteKindOf);
S3RE_FUNCTION(0x0058ecb0, AI_TakeBestCandidate);
S3RE_FUNCTION(0x0059dbb0, AI_CountSitesInArea);
S3RE_FUNCTION(0x0059dc70, AI_CountAreaSettlersOfType);
S3RE_FUNCTION(0x00593140, AI_TeamHasActivePlayer);

// 0x599510: The building standing on a map position, for the computer players (0xffff if none or off the map).
std::uint32_t AI_BuildingAt(const std::uint16_t* x, const std::uint16_t* y) {
    if (!OnAiMap(*x, *y)) {
        return kNone;  // AX only
    }
    const Tile& tile = AiTile(*x, *y);
    if (tile.object_number != 0 && (tile.flags & layout::kTileHasBuilding) != 0) {
        return tile.object_number;
    }
    return kNone;
}

// 0x5995c0: The economy area of a map position, for the computer players.
std::uint32_t AI_AreaAt(const std::uint16_t* x, const std::uint16_t* y) { return AreaOfTile(*x, *y); }

// 0x599670: The economy area of a building (of its door tile), for the computer players.
std::uint32_t AI_BuildingRecordArea(const layout::Building* building) {
    return AreaOfTile(building->door_x, building->door_y);
}

// 0x599870: The walk region at a map position for the computer players; on a tile without one it looks a few tiles
// further in +x (0xffff off the map).
std::uint32_t AI_WalkRegionAlongRow(std::uint32_t xArg, std::uint32_t yArg) {
    auto x = static_cast<std::uint16_t>(xArg);
    const auto y = static_cast<std::uint16_t>(yArg);
    const std::uint16_t sizeX = g_aiMapSizeX;
    if (x >= sizeX || y >= g_aiMapSizeY) {
        return kNone;  // AX only
    }
    // 0x5998ad..0x5998e2: at most 16 steps in +x, while x < size - 1.
    for (std::uint32_t steps = 0; AiTile(x, y).walk_region == 0 && steps < kWalkSearchSteps; ++steps) {
        const auto next = static_cast<std::uint16_t>(x + 1);
        x = next;
        if (static_cast<std::int32_t>(next) >= static_cast<std::int32_t>(sizeX) - 1) {
            break;
        }
    }
    return (TileIndex(x, y) & 0xffff0000u) | AiTile(x, y).walk_region;
}

// 0x599910: How many stones a stone object on a map position still holds (0 if there is none), for the computer
// players.
std::uint32_t AI_StoneAmountAt(const std::uint16_t* x, const std::uint16_t* y) {
    const std::uint8_t object = AiTile(*x, *y).object;
    if (object < kFirstStone || object > kLastStone) {
        return 0;
    }
    // The original subtracts the whole register: its upper half holds the
    // tile index * 3 of the address arithmetic.
    const std::uint32_t reg = ((TileIndex(*x, *y) * 3) & 0xffff0000u) | object;
    return kStoneUnitsBase - reg;
}

// 0x599950: Whether a tree stands on a map position, for the computer players.
std::uint32_t AI_IsTreeAt(const std::uint16_t* x, const std::uint16_t* y) {
    const std::uint8_t object = AiTile(*x, *y).object;
    return object >= kFirstTree && object <= kLastTree ? 1 : 0;
}

// 0x599990: The amount of the resource (ore, coal,... in the ground) on a map position, for the computer players (0 off
// the map).
std::uint32_t AI_ResourceAmountAt(const std::uint16_t* x, const std::uint16_t* y) {
    if (!OnAiMap(*x, *y)) {
        return 0;  // AX only
    }
    return AiTile(*x, *y).resources & kResourceAmountMask;
}

// 0x5999e0: The kind of resource in the ground of a map position (high nibble), for the computer players (0xffff off
// the map).
std::uint32_t AI_ResourceKindAt(const std::uint16_t* x, const std::uint16_t* y) {
    if (!OnAiMap(*x, *y)) {
        return kNone;  // AX only
    }
    return AiTile(*x, *y).resources & kResourceKindMask;
}

// 0x58ed30: The radius of the land a military building claims (the distance within which its 3500 / 4000 / 5000 nearest
// tiles lie), for the computer players' planning.
std::uint32_t AI_TerritoryRadius(const std::uint16_t* type) {
    std::size_t offset = 0;
    switch (*type) {  // the whole word (never narrowed into the uint8 enum)
    case Value(BuildingType::SmallTower): offset = kSmallTowerOffsets; break;
    case Value(BuildingType::LargeTower): offset = kLargeTowerOffsets; break;
    case Value(BuildingType::Castle): offset = kCastleOffsets; break;
    default: break;
    }
    const CGameData* world = g_aiWorld;
    return static_cast<std::uint16_t>(world->offsets[offset].distance);
}

// 0x58ed70: What kind of building site a building type needs (a mine, a field, a military building, a storehouse or an
// ordinary one), for the computer players' site search.
std::uint32_t AI_SiteKindOf(std::uint32_t typeArg) {
    using B = BuildingType;
    SiteKind kind = SiteKind::Ordinary;
    switch (static_cast<std::uint16_t>(typeArg)) {  // the whole word (never narrowed into the uint8 enum)
    case Value(B::Storehouse): kind = SiteKind::Storehouse; break;
    case Value(B::SmallTower):
    case Value(B::LargeTower):
    case Value(B::Castle): kind = SiteKind::Military; break;
    case Value(B::CoalMine):
    case Value(B::GoldMine):
    case Value(B::IronMine):
    case Value(B::SulfurMine):
    case Value(B::GemMine): kind = SiteKind::Mine; break;
    case Value(B::Vineyard):
    case Value(B::Farm):
    case Value(B::RiceFarm): kind = SiteKind::Field; break;
    default: break;  // (types above 37 too: the table covers 1..37 only)
    }
    return Value(kind);
}

// 0x58ecb0: Takes the best place found for a building type for building it: moves it to the "taken" candidates (57 +
// type) and clears it.
void AI_TakeBestCandidate(std::uint32_t typeArg) {
    const std::uint32_t type = typeArg & 0xffff;
    AiArea* data = g_aiPlayerData;
    // (Not range-checked.)
    AiCandidate& best = data->best[type];
    AiCandidate& taken = data->best[kOrderedCandidates + type];
    taken.score = best.score;
    taken.a = best.a;
    taken.b = best.b;
    best.score = 0;
    best.a = 0;
    best.b = 0;
}

// 0x59dbb0: How many construction sites a player has in an economy area, for the computer players.
std::uint32_t AI_CountSitesInArea(const std::uint8_t* player, const std::uint16_t* area) {
    std::uint32_t error = 0;
    std::uint16_t count = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        const layout::Building* building = ai::BuildingOf(id, &error);
        if (building != nullptr && building->owner == *player && building->buildup != 0) {
            const std::uint32_t number = id;
            if (*area == static_cast<std::uint16_t>(AI_BuildingArea(ai::LowWord(number)))) {
                ++count;
            }
        }
    } while (error == 0);
    return (error & 0xffff0000u) | count;
}

// 0x59dc70: How many settlers of a type an economy area has (the length of its settler list for the type), for the
// computer players.
std::uint32_t AI_CountAreaSettlersOfType(const std::uint8_t* type, const std::uint16_t* area) {
    const CGameData* world = g_aiWorld;
    // (Neither index is range-checked.)
    std::uint32_t count = 0;
    for (std::uint16_t settler = world->areas[*area].settlers_by_type[*type]; settler != 0;
         settler = world->settlers[settler].next) {
        ++count;
    }
    return count;
}

// 0x593140: Whether a player's team still has a player taking part (Player::active == 1; the player itself counts), for
// the computer players.
std::uint32_t AI_TeamHasActivePlayer(std::uint32_t player) {
    const CGameData* world = g_aiMapWorld;
    const std::int32_t team = world->players[player].team;
    for (std::size_t p = 0; p < kPlayers; ++p) {
        if (world->players[p].active == 1 && world->players[p].team == team) {
            return 1;
        }
    }
    return 0;
}

std::uint32_t AI_AreaInDirection(const std::uint16_t* x, const std::uint16_t* y, const std::uint16_t* direction);

S3RE_FUNCTION(0x00599760, AI_AreaInDirection);

namespace {

constexpr int kDirectionSearchSteps = 10;

// One step in a direction, clamped to the map.
void StepInDirection(std::uint16_t direction, std::uint32_t& x, std::uint32_t& y) {
    const std::uint32_t sizeX = g_aiMapSizeX, sizeY = g_aiMapSizeY;
    const auto right = [&] { x = x + 1 == sizeX ? sizeX - 1 : x + 1; };
    const auto down = [&] { y = y + 1 == sizeY ? sizeY - 1 : y + 1; };
    const auto left = [&] { x = x == 0 ? 0 : x - 1; };
    const auto up = [&] { y = y == 0 ? 0 : y - 1; };
    switch (direction) {
    case 0: right(); break;
    case 1:
        right();
        down();
        break;
    case 2: down(); break;
    case 3: left(); break;
    case 4:
        left();
        up();
        break;
    case 5: up(); break;
    default: break;  // no step
    }
}

}  // namespace

// 0x599760: The economy area at a map position for the computer players; on a tile without an area it looks up to 10
// tiles further in a direction (towards where the empire should expand).
std::uint32_t AI_AreaInDirection(const std::uint16_t* x, const std::uint16_t* y, const std::uint16_t* direction) {
    if (!OnAiMap(*x, *y)) {
        return kNone;  // AX only (the upper half is the caller's)
    }
    std::uint32_t tx = *x, ty = *y;
    for (int steps = 0; steps < kDirectionSearchSteps &&
                        AiTile(static_cast<std::uint16_t>(tx), static_cast<std::uint16_t>(ty)).area == 0;
         ++steps) {
        StepInDirection(*direction, tx, ty);
    }
    const auto fx = static_cast<std::uint16_t>(tx), fy = static_cast<std::uint16_t>(ty);
    return AreaAddressHigh(fx, fy) | AiTile(fx, fy).area;
}

}  // namespace s3re::game

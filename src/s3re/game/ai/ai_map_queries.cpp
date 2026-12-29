// The computer players' map and world queries (computer players A2;
// Rainer\CompMapWorkerAgent.cpp and CompHouseReq.cpp; re/computer_players.md).
// They read the world through g_aiWorld (0x7e3408) or g_aiMapWorld
// (0x7e7b60) and check positions against the AI's map size words
// g_aiMapSizeX / g_aiMapSizeY (16-bit compares). Coordinates are passed
// as pointers to words unless noted.
//
// Several of them return only AX: off the map the original sets AX on top
// of whatever its caller left in EAX's upper half, which our C++ can't
// reproduce (the callers compare AX); on the map the upper half is
// address arithmetic, which we reproduce (some callers store all of EAX).
//
//   0x00599510 AI_BuildingAt(x, y) fastcall: the building on tile (x, y)
//              (Tile::object_number with kTileHasBuilding), else 0xffff;
//              AX = 0xffff off the map.
//   0x005995c0 AI_AreaAt(x, y) fastcall: Tile::area of (x, y); AX =
//              0xffff off the map. EAX's upper half: the tile's word index
//              of the area field (x * 0x300 + y + 0x44d9).
//   0x00599670 AI_BuildingRecordArea(building) fastcall: the same for the
//              door tile of a building record (+0xa / +0xc).
//   0x00599870 AI_WalkRegionAlongRow(x, y) fastcall, values (CX, DX): the
//              walk region of (x, y), or while it is 0 of x+1, x+2, ... (at
//              most 16 steps, while x+k < map size x - 1); AX = 0xffff off
//              the map. EAX's upper half: the last x * 0x300 + y.
//   0x00599910 AI_StoneAmountAt(x, y) fastcall, no bounds check: 0x7f -
//              object for stone objects 0x73..0x7e (1..12 stones), else 0;
//              the original subtracts a register whose upper half is the
//              address arithmetic (reproduced).
//   0x00599950 AI_IsTreeAt(x, y) fastcall, no bounds check: 1 for tree
//              objects 0x44..0x53, else 0.
//   0x00599990 AI_ResourceAmountAt(x, y) fastcall: Tile::resources & 0x0f;
//              AX = 0 off the map.
//   0x005999e0 AI_ResourceKindAt(x, y) fastcall: Tile::resources & 0xf0;
//              AX = 0xffff off the map.
//   0x0058ed30 AI_TerritoryRadius(type) fastcall (ECX = const u16*): for a
//              small tower, large tower or castle the distance of the
//              3500th / 4000th / 5000th nearest map offset (MapOffset::
//              distance, sorted by distance: the radius of that many
//              tiles), else of offset 0. AX only; EAX's upper half is the
//              world pointer's (reproduced; the caller pushes EAX).
//   0x0058ed70 AI_SiteKindOf(type) fastcall (CX): AL = the kind of site a
//              building type needs (table 0x58edb0 + jump table 0x58ed9c):
//              2 storehouse, 3 military, 4 mine, 5 field (vineyard, farm,
//              rice farm), else 1.
//   0x0058ecb0 AI_TakeBestCandidate(type) fastcall (CX): moves
//              g_aiPlayerData->value.best[type] to best[57 + type] (the candidate
//              taken for building) and clears it. EAX = g_aiPlayerData.
//   0x0059dbb0 AI_CountSitesInArea(player, area) fastcall (const u8*,
//              const u16*): construction sites (Building::buildup != 0) of
//              the player whose area (AI_BuildingArea) is `area`, walking
//              ids through AI_GetBuilding. AX = the count, the upper half
//              the error flag's (0).
//   0x0059dc70 AI_CountAreaSettlersOfType(type, area) fastcall (const u8*,
//              const u16*): the length of the area's settler list of that
//              type (Area::settlers_by_type, Settler::next).
//   0x00593140 AI_TeamHasActivePlayer(player) stdcall: 1 if some player
//              with Player::active == 1 is in the player's team (itself
//              included), else 0 (g_aiMapWorld).

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "hooks.h"
#include "msvc6/leftover_register.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kMapRowTiles;
using layout::kPlayers;
using layout::Tile;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall AI_BuildingArea(const std::uint16_t* building);  // ai/ai_helpers.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kBuildingArea = 0x00599610;  // AI_BuildingArea

constexpr std::uint16_t kNone = 0xffff;
constexpr std::uint32_t kWalkSearchSteps = 16;

// Landscape objects (Tile::object, re/structs.md).
constexpr std::uint8_t kFirstTree = 0x44;
constexpr std::uint8_t kLastTree = 0x53;
constexpr std::uint8_t kFirstStone = 0x73;   // the largest stone (12 units)
constexpr std::uint8_t kLastStone = 0x7e;    // the smallest (1 unit)
constexpr std::uint32_t kStoneUnitsBase = 0x7f;  // units = 0x7f - object

constexpr std::uint8_t kResourceAmountMask = 0x0f;
constexpr std::uint8_t kResourceKindMask = 0xf0;

// The map offsets whose distance is the territory radius per military
// building (0x58ed30).
constexpr std::size_t kSmallTowerOffsets = 3500;
constexpr std::size_t kLargeTowerOffsets = 4000;
constexpr std::size_t kCastleOffsets = 5000;

// The kinds of site (0x58ed70).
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
    static_assert(sizeof(void*) != 4 || (offsetof(CGameData, tiles) + offsetof(Tile, area)) % sizeof(Tile) == 0);
    return (TileIndex(x, y) + kAreaWordIndex) & 0xffff0000u;
}

std::uint32_t AreaOfTile(std::uint16_t x, std::uint16_t y) {
    if (!OnAiMap(x, y)) {
        return kNone;  // AX only (the upper half is the caller's)
    }
    return AreaAddressHigh(x, y) | AiTile(x, y).area;
}

}  // namespace

using CoordFn = std::uint32_t(__fastcall*)(const std::uint16_t* x, const std::uint16_t* y);
using CountFn = std::uint32_t(__fastcall*)(const std::uint8_t* key, const std::uint16_t* area);

std::uint32_t __fastcall AI_BuildingAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t __fastcall AI_AreaAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t __fastcall AI_BuildingRecordArea(const layout::Building* building);
std::uint32_t __fastcall AI_WalkRegionAlongRow(std::uint32_t x, std::uint32_t y);
std::uint32_t __fastcall AI_StoneAmountAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t __fastcall AI_IsTreeAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t __fastcall AI_ResourceAmountAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t __fastcall AI_ResourceKindAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t __fastcall AI_TerritoryRadius(const std::uint16_t* type);
std::uint32_t __fastcall AI_SiteKindOf(std::uint32_t type);
void __fastcall AI_TakeBestCandidate(std::uint32_t type);
std::uint32_t __fastcall AI_CountSitesInArea(const std::uint8_t* player, const std::uint16_t* area);
std::uint32_t __fastcall AI_CountAreaSettlersOfType(const std::uint8_t* type, const std::uint16_t* area);
std::uint32_t __stdcall AI_TeamHasActivePlayer(std::uint32_t player);

S3RE_HOOK(0x00599510, AI_BuildingAt, decltype(&AI_BuildingAt), Original_AI_BuildingAt, AI_BuildingAt);
S3RE_HOOK(0x005995c0, AI_AreaAt, decltype(&AI_AreaAt), Original_AI_AreaAt, AI_AreaAt);
using BuildingFn = decltype(&AI_BuildingRecordArea);
S3RE_HOOK(0x00599670, AI_BuildingRecordArea, BuildingFn, Original_AI_BuildingRecordArea, AI_BuildingRecordArea);
using ValueCoordFn = decltype(&AI_WalkRegionAlongRow);
S3RE_HOOK(0x00599870, AI_WalkRegionAlongRow, ValueCoordFn, Original_AI_WalkRegionAlongRow, AI_WalkRegionAlongRow);
S3RE_HOOK(0x00599910, AI_StoneAmountAt, decltype(&AI_StoneAmountAt), Original_AI_StoneAmountAt, AI_StoneAmountAt);
S3RE_HOOK(0x00599950, AI_IsTreeAt, decltype(&AI_IsTreeAt), Original_AI_IsTreeAt, AI_IsTreeAt);
S3RE_HOOK(0x00599990, AI_ResourceAmountAt, decltype(&AI_ResourceAmountAt), Original_AI_ResourceAmountAt, AI_ResourceAmountAt);
S3RE_HOOK(0x005999e0, AI_ResourceKindAt, decltype(&AI_ResourceKindAt), Original_AI_ResourceKindAt, AI_ResourceKindAt);
using TypePtrFn = decltype(&AI_TerritoryRadius);
S3RE_HOOK(0x0058ed30, AI_TerritoryRadius, TypePtrFn, Original_AI_TerritoryRadius, AI_TerritoryRadius);
using TypeFn = decltype(&AI_SiteKindOf);
S3RE_HOOK(0x0058ed70, AI_SiteKindOf, TypeFn, Original_AI_SiteKindOf, AI_SiteKindOf);
S3RE_HOOK(0x0058ecb0, AI_TakeBestCandidate, decltype(&AI_TakeBestCandidate), Original_AI_TakeBestCandidate, AI_TakeBestCandidate);
S3RE_HOOK(0x0059dbb0, AI_CountSitesInArea, decltype(&AI_CountSitesInArea), Original_AI_CountSitesInArea, AI_CountSitesInArea);
S3RE_HOOK(0x0059dc70, AI_CountAreaSettlersOfType, decltype(&AI_CountAreaSettlersOfType), Original_AI_CountAreaSettlersOfType,
          AI_CountAreaSettlersOfType);
using PlayerFn = decltype(&AI_TeamHasActivePlayer);
S3RE_HOOK(0x00593140, AI_TeamHasActivePlayer, PlayerFn, Original_AI_TeamHasActivePlayer, AI_TeamHasActivePlayer);

// Purpose: The building standing on a map position, for the computer
// players (0xffff if none or off the map).
std::uint32_t __fastcall AI_BuildingAt(const std::uint16_t* x, const std::uint16_t* y) {
    if (!OnAiMap(*x, *y)) {
        return kNone;  // AX only
    }
    const Tile& tile = AiTile(*x, *y);
    if (tile.object_number != 0 && (tile.flags & layout::kTileHasBuilding) != 0) {
        return tile.object_number;
    }
    return kNone;
}

// Purpose: The economy area of a map position, for the computer players.
std::uint32_t __fastcall AI_AreaAt(const std::uint16_t* x, const std::uint16_t* y) {
    return AreaOfTile(*x, *y);
}

// Purpose: The economy area of a building (of its door tile), for the
// computer players.
std::uint32_t __fastcall AI_BuildingRecordArea(const layout::Building* building) {
    return AreaOfTile(building->door_x, building->door_y);
}

// Purpose: The walk region at a map position for the computer players; on
// a tile without one it looks a few tiles further in +x (0xffff off the
// map).
std::uint32_t __fastcall AI_WalkRegionAlongRow(std::uint32_t xArg, std::uint32_t yArg) {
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

// Purpose: How many stones a stone object on a map position still holds
// (0 if there is none), for the computer players.
std::uint32_t __fastcall AI_StoneAmountAt(const std::uint16_t* x, const std::uint16_t* y) {
    const std::uint8_t object = AiTile(*x, *y).object;
    if (object < kFirstStone || object > kLastStone) {
        return 0;
    }
    // The original subtracts the whole register: its upper half holds the
    // tile index * 3 of the address arithmetic.
    const std::uint32_t reg = ((TileIndex(*x, *y) * 3) & 0xffff0000u) | object;
    return kStoneUnitsBase - reg;
}

// Purpose: Whether a tree stands on a map position, for the computer
// players.
std::uint32_t __fastcall AI_IsTreeAt(const std::uint16_t* x, const std::uint16_t* y) {
    const std::uint8_t object = AiTile(*x, *y).object;
    return object >= kFirstTree && object <= kLastTree ? 1 : 0;
}

// Purpose: The amount of the resource (ore, coal, ... in the ground) on a
// map position, for the computer players (0 off the map).
std::uint32_t __fastcall AI_ResourceAmountAt(const std::uint16_t* x, const std::uint16_t* y) {
    if (!OnAiMap(*x, *y)) {
        return 0;  // AX only
    }
    return AiTile(*x, *y).resources & kResourceAmountMask;
}

// Purpose: The kind of resource in the ground of a map position (high
// nibble), for the computer players (0xffff off the map).
std::uint32_t __fastcall AI_ResourceKindAt(const std::uint16_t* x, const std::uint16_t* y) {
    if (!OnAiMap(*x, *y)) {
        return kNone;  // AX only
    }
    return AiTile(*x, *y).resources & kResourceKindMask;
}

// Purpose: The radius of the land a military building claims (the
// distance within which its 3500 / 4000 / 5000 nearest tiles lie), for
// the computer players' planning.
std::uint32_t __fastcall AI_TerritoryRadius(const std::uint16_t* type) {
    std::size_t offset = 0;
    switch (*type) {  // the whole word (never narrowed into the uint8 enum)
    case Value(BuildingType::SmallTower): offset = kSmallTowerOffsets; break;
    case Value(BuildingType::LargeTower): offset = kLargeTowerOffsets; break;
    case Value(BuildingType::Castle): offset = kCastleOffsets; break;
    default: break;
    }
    const CGameData* world = g_aiWorld;
    // AX: the distance's low word; the upper half is the world pointer's.
    const auto distance = static_cast<std::uint16_t>(world->offsets[offset].distance);
    return msvc6::WordOverLeftover(world, distance);
}

// Purpose: What kind of building site a building type needs (a mine, a
// field, a military building, a storehouse or an ordinary one), for the
// computer players' site search.
std::uint32_t __fastcall AI_SiteKindOf(std::uint32_t typeArg) {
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
    return Value(kind);  // AL only
}

// Purpose: Takes the best place found for a building type for building
// it: moves it to the "taken" candidates and clears it.
void __fastcall AI_TakeBestCandidate(std::uint32_t typeArg) {
    const std::uint32_t type = typeArg & 0xffff;
    AiAreaNode* data = g_aiPlayerData;
    // (Not range-checked, like the original's address arithmetic.)
    AiCandidate& best = data->value.best[type];
    AiCandidate& taken = data->value.best[kOrderedCandidates + type];
    taken.score = best.score;
    taken.a = best.a;
    taken.b = best.b;
    best.score = 0;
    best.a = 0;
    best.b = 0;
}

// Purpose: How many construction sites a player has in an economy area,
// for the computer players.
std::uint32_t __fastcall AI_CountSitesInArea(const std::uint8_t* player, const std::uint16_t* area) {
    using BuildingAreaFn = std::uint32_t(__fastcall*)(const std::uint32_t* id);
    std::uint32_t error = 0;
    std::uint16_t count = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        const layout::Building* building = ai::BuildingOf(id, &error);
        if (building != nullptr && building->owner == *player && building->buildup != 0) {
            const std::uint32_t number = id;
            if (*area == static_cast<std::uint16_t>(S3RE_CALL(kBuildingArea, AI_BuildingArea)(ai::LowWord(number)))) {
                ++count;
            }
        }
    } while (error == 0);
    return (error & 0xffff0000u) | count;
}

// Purpose: How many settlers of a type an economy area has (the length of
// its settler list for the type), for the computer players.
std::uint32_t __fastcall AI_CountAreaSettlersOfType(const std::uint8_t* type, const std::uint16_t* area) {
    const CGameData* world = g_aiWorld;
    // Neither index is range-checked (indexes past the arrays read what lies
    // there, like the original).
    std::uint32_t count = 0;
    for (std::uint16_t settler = world->areas[*area].settlers_by_type[*type]; settler != 0;
         settler = world->settlers[settler].next) {
        ++count;
    }
    return count;
}

// Purpose: Whether a player's team still has a player taking part
// (Player::active == 1; the player itself counts), for the computer
// players.
std::uint32_t __stdcall AI_TeamHasActivePlayer(std::uint32_t player) {
    const CGameData* world = g_aiMapWorld;
    const std::int32_t team = world->players[player].team;
    for (std::size_t p = 0; p < kPlayers; ++p) {
        if (world->players[p].active == 1 && world->players[p].team == team) {
            return 1;
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// 0x599760 AI::AreaInDirection (session 55)
// ---------------------------------------------------------------------------
//
//   0x00599760 AI_AreaInDirection(x, y, direction) fastcall (const u16* x,
//              const u16* y, stack const u16* direction; ret 4): Tile::area
//              of (x, y), or while it is 0 of the tile one step further in
//              the direction (at most 10 steps; 0 x+1, 1 x+1 y+1, 2 y+1,
//              3 x-1, 4 x-1 y-1, 5 y-1, others stay; jump table 0x599850;
//              clamped to the map; the direction word is read again for
//              every step). AX = 0xffff off the map (upper half the
//              caller's); else EAX's upper half is that of the area word's
//              index (x * 0x300 + y + 0x44d9). Its caller
//              (GLOBAL_EXPAND_EMPIRE_AGENT::MakeBuildOrders 0x56cd90) uses AX.

std::uint32_t __fastcall AI_AreaInDirection(const std::uint16_t* x, const std::uint16_t* y,
                                            const std::uint16_t* direction);

using DirectionAreaFn = decltype(&AI_AreaInDirection);
S3RE_HOOK(0x00599760, AI_AreaInDirection, DirectionAreaFn, Original_AI_AreaInDirection, AI_AreaInDirection);

namespace {

constexpr int kDirectionSearchSteps = 10;

// One step in a direction, clamped to the map (0x5997c4..0x599812).
void StepInDirection(std::uint16_t direction, std::uint32_t& x, std::uint32_t& y) {
    const std::uint32_t sizeX = g_aiMapSizeX, sizeY = g_aiMapSizeY;
    const auto right = [&] { x = x + 1 == sizeX ? sizeX - 1 : x + 1; };
    const auto down = [&] { y = y + 1 == sizeY ? sizeY - 1 : y + 1; };
    const auto left = [&] { x = x == 0 ? 0 : x - 1; };
    const auto up = [&] { y = y == 0 ? 0 : y - 1; };
    switch (direction) {
    case 0: right(); break;
    case 1: right(); down(); break;
    case 2: down(); break;
    case 3: left(); break;
    case 4: left(); up(); break;
    case 5: up(); break;
    default: break;  // no step
    }
}

}  // namespace

// Purpose: The economy area at a map position for the computer players; on
// a tile without an area it looks up to 10 tiles further in a direction
// (probably towards where the empire should expand).
std::uint32_t __fastcall AI_AreaInDirection(const std::uint16_t* x, const std::uint16_t* y,
                                            const std::uint16_t* direction) {
    if (!OnAiMap(*x, *y)) {
        return kNone;  // AX only (the upper half is the caller's)
    }
    std::uint32_t tx = *x, ty = *y;
    for (int steps = 0; steps < kDirectionSearchSteps && AiTile(static_cast<std::uint16_t>(tx),
                                                                static_cast<std::uint16_t>(ty)).area == 0;
         ++steps) {
        StepInDirection(*direction, tx, ty);
    }
    const auto fx = static_cast<std::uint16_t>(tx), fy = static_cast<std::uint16_t>(ty);
    return AreaAddressHigh(fx, fy) | AiTile(fx, fy).area;
}

}  // namespace s3re::game

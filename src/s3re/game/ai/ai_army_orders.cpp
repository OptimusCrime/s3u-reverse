// The military AI's orders (Rainer\CompMapWorkerAgent.cpp; re/computer_players.md "Army"): picking military buildings to
// gather at or attack, checking running attacks, and sending thieves and geologists. None of these range-check the
// player or group.

#include "game/ai/ai_army_orders.h"
#include "game/ai/ai_census.h"
#include "game/ai/ai_enemy_search.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_land_queries.h"
#include "game/ai/ai_site_queries.h"
#include "game/world.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/enums/settler_types.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "msvc6/range_errors.h"
#include "registration.h"
#include "system/program.h"
#include "msvc6/format.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kMapRowTiles;

namespace {

constexpr std::uint32_t kGroupSlots = 100;
constexpr std::uint32_t kOrderBits = 32000;
constexpr std::uint32_t kGarrisonBits = 4000;  // g_aiGarrisonedBuildings is a std::bitset<4000>
constexpr std::uint32_t kFirstGroup = 1;
constexpr std::uint32_t kLastGroup = 9;
constexpr std::int32_t kFarthest = 0x7fffffff;
constexpr std::int32_t kMostSoldiers = 5000;  // WeakestFrontierMilitaryBuilding starts below this
constexpr std::int32_t kBorderStep = 18;      // NearestFreeInteriorMilitaryBuilding's probes
constexpr std::int32_t kBorderHalfStep = 9;
constexpr std::int32_t kFrontierMargin = 5;            // added to the territory radius
constexpr std::size_t kSmallTowerRadiusOffset = 3500;  // map offset whose distance is the territory radius
constexpr std::size_t kLargeTowerRadiusOffset = 4000;
constexpr std::size_t kCastleRadiusOffset = 5000;
constexpr std::uint32_t kAttacker = 1;  // mission 56: player 1 attacks player 0
constexpr std::uint32_t kDefender = 0;
constexpr std::uint32_t kAssaultDelay = 2200;  // + up to 549 less
constexpr std::uint32_t kAssaultDelaySpread = 550;
constexpr std::uint32_t kDefenceDistance = 135;  // CheckGroupTargets: a defence ends without enemies this close
constexpr std::uint32_t kAttackDistance = 60;
constexpr std::uint32_t kSafeDistance = 18;  // thieves and geologists go where no enemy is this close
constexpr int kPointTries = 5;
constexpr int kThievesPerCall = 6;
constexpr std::int32_t kGeologistCallInterval = 6;  // SendGeologists works every 7th call
constexpr std::uint16_t kStayBusyDraw = 1000;       // a busy geologist is freed when a draw is below this
constexpr std::uint16_t kShortSearchDraw = 0x1000;
constexpr std::int32_t kLongSearch = 5000;  // the first map offset searched
constexpr std::int32_t kShortSearch = 500;
constexpr std::uint32_t kNearMask = 63;  // RandomPointNearSettler: offsets 0..63
constexpr std::uint32_t kFarMask = 127;
constexpr std::size_t kTextBytes = 256;

std::uint32_t Random() { return g_aiMapWorld->Random(); }

std::int32_t DistanceBetween(std::uint32_t x0, std::uint32_t y0, std::uint32_t x1, std::uint32_t y1) {
    return TileDistance(x0, y0, x1, y1);
}

bool IsOnMap(std::int32_t v) { return AI_IsOnMap(v); }

std::uint32_t ClampToMap(std::int32_t* x, std::int32_t* y) { return AI_ClampToMap(x, y); }

std::int32_t CountEnemySoldiersNear(std::uint32_t x, std::uint32_t y, std::uint32_t distance, std::uint32_t player) {
    return AI_CountEnemySoldiersNear(&g_aiEnemySearch.get(), x, y, distance, player);
}

void ResetUnitGroup(std::uint32_t player, std::uint32_t group) { AI_ResetUnitGroup(player, group); }

template <typename... Args>
void Format(char* text, const GameText& format, Args... args) {
    msvc6::Sprintf(text, format.c_str(), args...);
}

// Writes a line to the debug output.
template <typename... Args>
void LogDebugString(const GameText& format, Args... args) {
    char text[kTextBytes];
    Format(text, format, args...);
    TellDebugger(text);
}

// A tile by its flat index x * 0x300 + y (wrapping).
const layout::Tile& TileAt(const CGameData* world, std::uint32_t x, std::uint32_t y) {
    return (&world->tiles[0][0])[x * kMapRowTiles + y];
}

const layout::Building& BuildingAt(const CGameData* world, std::uint32_t id) { return (&world->buildings[0])[id]; }
const layout::Settler& SettlerAt(const CGameData* world, std::uint32_t id) { return (&world->settlers[0])[id]; }

std::uint16_t& TargetBuilding(std::uint32_t index) { return (&g_aiCensus.get().group_target_buildings[0][0])[index]; }

// The bitset dword of a settler, checked like std::bitset (>= 32000: _Xran).
std::uint32_t& OrderWord(std::uint32_t settler) {
    std::uint32_t* bits = g_aiGroupOrders.get().settlers_with_orders;
    if (settler >= kOrderBits) {
        msvc6::ThrowBitsetPosition();  // std::bitset::_Xran (throws)
    }
    return bits[settler >> 5];
}

// A group of the player names the building in its target words.
bool UsedByGroup(std::uint32_t player, std::uint32_t building) {
    const AiGroupTarget* targets = &g_aiGroupOrders.get().group_targets[0][0] + player * kUnitGroups;
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        if (targets[group].patrol0 == building || targets[group].patrol1 == building) {
            return true;
        }
    }
    return false;
}

// 0x58ab44..0x58abfe: FreeTileArea at a probe is another area (and not 0).
bool OtherAreaAt(std::uint32_t x, std::uint32_t y, std::uint32_t area) {
    const auto found = AI_FreeTileArea(x, y);
    return found != area && found != 0;
}

// The three searches for an own military building away from the border, which differ only in this. "At the border": 18
// tiles away in one of four directions lies another area (original quirk, kept: two of the four use the searched x
// instead of the building's).
struct InteriorSearch {
    bool barracks;               // barracks count (not in AI::FreeInteriorMilitaryBuildingNear_AlwaysNone)
    bool skipPatrolled;          // skip buildings a group patrols
    std::int32_t startDistance;  // the best distance at the start
    bool
        samePointArea;  // keep only doors in the area of (x, y), or any if that is 0 (not in AI::NearestInteriorMilitaryBuilding)
};
constexpr InteriorSearch kNearestFreeSearch{true, true, kFarthest, true};  // 0x58aa70
constexpr InteriorSearch kNearestSearch{true, false, kFarthest, false};    // 0x58acd0
// 0x58af60: original bug, the best distance starts at 0 and only a smaller
// (negative) TileDistance would be kept, so it finds nothing.
constexpr InteriorSearch kAlwaysNoneSearch{false, true, 0, true};

std::uint32_t FindInteriorMilitaryBuilding(std::uint32_t player, std::uint32_t x, std::uint32_t y,
                                           const InteriorSearch& search) {
    // (AI::NearestInteriorMilitaryBuilding doesn't read the point's tile at all)
    const std::uint16_t pointArea = search.samePointArea ? TileAt(g_aiMapWorld, x, y).area : 0;
    std::int32_t nearest = search.startDistance;
    std::uint32_t result = 0;
    for (std::uint32_t id = 1; id < g_aiMapWorld.get()->building_high_water + 1; ++id) {
        const layout::Building& building = BuildingAt(g_aiMapWorld, id);
        if (building.owner != player || building.buildup != 0) {
            continue;
        }
        switch (building.art) {
        case BuildingType::SmallTower:
        case BuildingType::LargeTower:
        case BuildingType::Castle: break;
        case BuildingType::Barracks:
            if (search.barracks) {
                break;
            }
            continue;
        default: continue;
        }
        if (search.skipPatrolled && UsedByGroup(player, id)) {
            continue;
        }
        const std::uint32_t bx = building.x;
        const std::uint32_t by = building.y;
        const std::uint16_t area = TileAt(g_aiMapWorld, building.door_x, building.door_y).area;
        bool border = OtherAreaAt(bx - kBorderStep, by, area);
        border |= OtherAreaAt(bx + kBorderStep, by, area);
        border |= OtherAreaAt(x - kBorderHalfStep, by - kBorderStep, area);  // the searched x (original quirk)
        if (OtherAreaAt(x + kBorderHalfStep, by + kBorderStep, area) || border) {
            continue;
        }
        const std::int32_t distance = DistanceBetween(x, y, building.x, building.y);
        if (distance >= nearest) {
            continue;
        }
        if (search.samePointArea) {
            const layout::Building& again = BuildingAt(g_aiMapWorld, id);
            const std::uint16_t doorArea = TileAt(g_aiMapWorld, again.door_x, again.door_y).area;
            if (doorArea != pointArea && pointArea != 0) {
                continue;
            }
        }
        nearest = distance;
        result = id;
    }
    return result;
}

// The dword of g_aiGarrisonedBuildings holding a building's bit, checked like std::bitset<4000> (>= 4000: _Xran, which
// throws).
std::uint32_t GarrisonWord(std::uint32_t building) {
    if (building >= kGarrisonBits) {
        msvc6::ThrowBitsetPosition();
    }
    return g_aiGarrisonedBuildings.get()[building >> 5];
}

// The territory radius of the military building types the frontier search
// knows, or false for other types.
bool TerritoryRadius(const CGameData* world, BuildingType type, std::int32_t& radius) {
    switch (type) {
    case BuildingType::SmallTower: radius = world->offsets[kSmallTowerRadiusOffset].distance; return true;
    case BuildingType::LargeTower: radius = world->offsets[kLargeTowerRadiusOffset].distance; return true;
    case BuildingType::Castle: radius = world->offsets[kCastleRadiusOffset].distance; return true;
    default: return false;
    }
}

// A tile in another area than `area` at (x, y) (only x is checked against
// the map).
bool OtherAreaOnMap(std::int32_t x, std::int32_t y, std::uint16_t area) {
    return TileAt(g_aiMapWorld, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y)).area != area;
}

// 0x594f7b..0x59500d: one random offset of the given size, sign first.
std::int32_t RandomOffset(std::uint32_t mask) {
    if (Random() & 1) {
        return -static_cast<std::int32_t>(Random() & 0xffff & mask);
    }
    return static_cast<std::int32_t>(Random() & 0xffff & mask);
}

std::uint32_t RandomPointNear(std::uint32_t settler, std::int32_t* x, std::int32_t* y, std::uint32_t mask) {
    const std::int32_t dx = RandomOffset(mask);
    const std::int32_t dy = RandomOffset(mask);
    const layout::Settler& record = SettlerAt(g_aiMapWorld, settler);
    *x = record.x + dx;
    *y = record.y + dy;
    return ClampToMap(x, y);
}

using PointFn = std::uint32_t (*)(std::uint32_t settler, std::int32_t* x, std::int32_t* y);

// 0x594ec0..0x594f37 / 0x595226..0x59529d: a random point without enemy
// soldiers near it, and the settler sent there. After the first point up
// to five more are drawn; one found by the fifth is not used.
void SendToSafePoint(PointFn point, std::uint32_t player, std::uint32_t settler, std::int32_t& x, std::int32_t& y) {
    point(settler, &x, &y);
    int tries = kPointTries;
    if (CountEnemySoldiersNear(x, y, kSafeDistance, player) != 0) {
        for (;;) {
            const int left = tries--;
            if (left <= 0) {
                return;
            }
            point(settler, &x, &y);
            if (CountEnemySoldiersNear(x, y, kSafeDistance, player) == 0) {
                break;
            }
        }
        if (tries <= 0) {
            return;
        }
    }
    g_aiCommandSender->SendMoveSettler(player, settler, x, y);
}

}  // namespace

std::uint32_t AI_NearestFreeInteriorMilitaryBuilding(void* self, std::uint32_t player, std::uint32_t x,
                                                     std::uint32_t y);
std::uint32_t AI_WeakestFrontierMilitaryBuilding(void* self, std::uint32_t unused, std::uint32_t player,
                                                 std::int32_t region);
std::uint32_t AI_NearestInteriorMilitaryBuilding(void* self, std::uint32_t player, std::uint32_t x, std::uint32_t y);
std::uint32_t AI_FreeInteriorMilitaryBuildingNear_AlwaysNone(void* self, std::uint32_t player, std::uint32_t x,
                                                             std::uint32_t y);
std::uint32_t AI_FirstUnassignedMilitaryBuilding(void* self, std::uint32_t player);
void AI_Mission56FinalAssault(void* ecx);
void AI_Army_CheckGroupTargets(std::uint32_t player, float ratio);
std::uint32_t AI_RandomPointNearSettler(std::uint32_t settler, std::int32_t* x, std::int32_t* y);
std::uint32_t AI_RandomPointNearSettlerFar(std::uint32_t settler, std::int32_t* x, std::int32_t* y);
void AI_SendThieves(std::uint32_t player);
void AI_SendGeologists(std::uint32_t player);

S3RE_FUNCTION(0x0058aa70, AI_NearestFreeInteriorMilitaryBuilding);
S3RE_FUNCTION(0x0058acd0, AI_NearestInteriorMilitaryBuilding);
S3RE_FUNCTION(0x0058af60, AI_FreeInteriorMilitaryBuildingNear_AlwaysNone);
S3RE_FUNCTION(0x0058ae90, AI_FirstUnassignedMilitaryBuilding);
S3RE_FUNCTION(0x0058a7e0, AI_WeakestFrontierMilitaryBuilding);
S3RE_FUNCTION(0x00594d40, AI_Mission56FinalAssault);
S3RE_FUNCTION(0x00594a10, AI_Army_CheckGroupTargets);
S3RE_FUNCTION(0x00594f70, AI_RandomPointNearSettler);
S3RE_FUNCTION(0x005952d0, AI_RandomPointNearSettlerFar);
S3RE_FUNCTION(0x00594e70, AI_SendThieves);
S3RE_FUNCTION(0x00595050, AI_SendGeologists);

// 0x58aa70: Finds the computer player's nearest military building inside its land (not at the border, not used by a
// unit group), as a unit group's patrol point.
std::uint32_t AI_NearestFreeInteriorMilitaryBuilding(void* /*self*/, std::uint32_t player, std::uint32_t x,
                                                     std::uint32_t y) {
    return FindInteriorMilitaryBuilding(player, x, y, kNearestFreeSearch);
}

// 0x58acd0: Finds the computer player's nearest military building inside its land (not at the border), as the place a
// new attack's soldiers gather (AI_StartAttack).
std::uint32_t AI_NearestInteriorMilitaryBuilding(void* /*self*/, std::uint32_t player, std::uint32_t x,
                                                 std::uint32_t y) {
    return FindInteriorMilitaryBuilding(player, x, y, kNearestSearch);
}

// 0x58af60: Meant to find a free interior tower or castle near a point as a unit group's patrol point. Original bug,
// kept: its best distance starts at 0 and only a smaller one is taken, so it never finds one.
std::uint32_t AI_FreeInteriorMilitaryBuildingNear_AlwaysNone(void* /*self*/, std::uint32_t player, std::uint32_t x,
                                                             std::uint32_t y) {
    return FindInteriorMilitaryBuilding(player, x, y, kAlwaysNoneSearch);
}

// 0x58ae90: Finds the computer player's first tower or castle that has no garrison (and none on the way) and that no
// unit group patrols, so that a group can be sent to guard it.
std::uint32_t AI_FirstUnassignedMilitaryBuilding(void* /*self*/, std::uint32_t player) {
    for (std::uint32_t id = 1; id < g_aiMapWorld.get()->building_high_water + 1; ++id) {
        const layout::Building& building = BuildingAt(g_aiMapWorld, id);
        if (building.owner != player) {
            continue;
        }
        switch (building.art) {
        case BuildingType::SmallTower:
        case BuildingType::LargeTower:
        case BuildingType::Castle: break;
        default: continue;
        }
        if ((GarrisonWord(id) & (1u << (id & 31))) != 0 || UsedByGroup(player, id)) {
            continue;
        }
        return id;
    }
    return 0;
}

// 0x58a7e0: Finds the computer player's weakest guarded military building at the frontier (in a walk region), as the
// target of an attack by another player (mission 56) or the place to strengthen (AI_StartAttack). "Frontier": a tile a
// little beyond its territory radius, in one of four directions, lies in another area.
std::uint32_t AI_WeakestFrontierMilitaryBuilding(void* /*self*/, std::uint32_t /*unused*/, std::uint32_t player,
                                                 std::int32_t region) {
    std::int32_t fewest = kMostSoldiers;
    std::uint32_t result = 0;
    for (std::uint32_t id = 1; id < g_aiMapWorld.get()->building_high_water + 1; ++id) {
        const CGameData* world = g_aiMapWorld;
        const layout::Building& building = BuildingAt(world, id);
        if (building.owner != player || building.buildup != 0) {
            continue;
        }
        if (region > -1 &&
            TileAt(world, building.door_x, building.door_y).walk_region != static_cast<std::uint32_t>(region)) {
            continue;
        }
        std::int32_t radius = 0;
        if (!TerritoryRadius(world, building.art, radius)) {
            continue;
        }
        const std::int32_t reach = radius + kFrontierMargin;
        const std::int32_t bx = building.x;
        const std::int32_t by = building.y;
        const std::uint16_t area = TileAt(world, building.door_x, building.door_y).area;
        // 0x58a8f6..0x58a9f9: probes left, right, upper left, lower right.
        bool frontier = false;
        if (IsOnMap(bx - reach) && OtherAreaOnMap(bx - reach, by, area)) {
            frontier = true;
        }
        if (IsOnMap(bx + reach) && OtherAreaOnMap(bx + reach, by, area)) {
            frontier = true;
        }
        if (IsOnMap(by - reach) && IsOnMap(bx - reach / 2) && OtherAreaOnMap(bx - reach / 2, by - reach, area)) {
            frontier = true;
        }
        if (IsOnMap(by + reach) && IsOnMap(bx + reach / 2) && OtherAreaOnMap(bx + reach / 2, by + reach, area)) {
            frontier = true;
        }
        if (!frontier) {
            continue;
        }
        std::int32_t soldiers = 0;
        for (std::uint32_t soldier = BuildingAt(g_aiMapWorld, id).garrison; soldier != 0;
             soldier = SettlerAt(g_aiMapWorld, soldier).next) {
            ++soldiers;
        }
        if (soldiers < fewest) {
            fewest = soldiers;
            result = id;
        }
    }
    return result;
}

// 0x594d40: The scripted final assault of campaign mission 56: all of player 1's unit groups attack player 0's weakest
// frontier building.
void AI_Mission56FinalAssault(void* /*ecx*/) {
    const std::uint32_t region = AI_StartPositionWalkRegion(kAttacker);
    const std::uint32_t target = AI_WeakestFrontierMilitaryBuilding(&g_aiEnemySearch.get(), kAttacker, kDefender,
                                                                    static_cast<std::int32_t>(region));
    if (target == 0) {
        return;
    }
    AiGroupOrders& orders = g_aiGroupOrders.get();
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        AiGroupTarget& words = orders.group_targets[kAttacker][group];
        words.patrol0 = 0;
        words.patrol1 = 0;
        words.prey = 0;
        g_aiCensus.get().group_target_buildings[kAttacker][group] = static_cast<std::uint16_t>(target);
        orders.group_flags[kAttacker][group] = 0;
        const std::uint32_t draw = Random() & 0xffff;
        char text[kTextBytes];
        Format(text, texts::kRandom55, draw);
        DebugLog(text);
        std::uint32_t& delay = g_aiArmyState.get().attack_delays[kAttacker][group];
        delay += kAssaultDelay - draw % kAssaultDelaySpread;
        const layout::Building& building = BuildingAt(g_aiMapWorld, target);
        g_aiCommandSender->SendMoveGroup(kAttacker, group, building.x, building.y);
    }
}

// 0x594a10: Ends a computer player's defences and attacks that are over or hopeless: a defence without enemies left, an
// attack on a building that is now its own, or one against more enemies than its soldiers (times `ratio`) can take.
void AI_Army_CheckGroupTargets(std::uint32_t player, float ratio) {
    const std::uint32_t base = player * kUnitGroups;
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        const std::uint32_t index = base + group;
        const std::uint32_t target = TargetBuilding(index);
        if (target == 0) {
            continue;
        }
        if ((&g_aiCensus.get().group_defending[0][0])[index] != 0) {
            const layout::Building& building = BuildingAt(g_aiMapWorld, target);
            const std::int32_t enemies = CountEnemySoldiersNear(building.x, building.y, kDefenceDistance, player);
            LogDebugString(texts::kAiDefence, target, group, enemies);
            if (enemies != 0) {
                continue;
            }
            LogDebugString(texts::kAiDefenceOver, target, player, group);
            ResetUnitGroup(player, group);
            continue;
        }
        if (BuildingAt(g_aiMapWorld, target).owner == player) {
            LogDebugString(texts::kAiAttackOwnBuilding, target, player, group);
            ResetUnitGroup(player, group);
            continue;
        }
        g_aiGroupOrders->CountSpareSoldiers(player);  // (unused)
        const layout::Building& building = BuildingAt(g_aiMapWorld, target);
        const std::int32_t enemies = CountEnemySoldiersNear(building.x, building.y, kAttackDistance, player);
        if ((&g_aiGroupOrders.get().group_flags[0][0])[index] != 0) {
            // 0x594ba8..0x594c57: a steal attack.
            CGameData* world = g_aiMapWorld;
            const layout::Settler& first = SettlerAt(world, (&world->active_settlers[0][0][0])[index * kGroupSlots]);
            const std::int32_t defenders = CountEnemySoldiersNear(first.x, first.y, kAttackDistance, player);
            const std::uint32_t tenth =
                static_cast<std::uint32_t>((&g_aiMapWorld.get()->active_settler_counts[0][0])[index]) / 10;
            if (tenth < static_cast<std::uint32_t>(enemies) || tenth < static_cast<std::uint32_t>(defenders)) {
                LogDebugString(texts::kAiStealTargetDeleted, target);
                for (std::uint32_t other = kFirstGroup; other <= kLastGroup; ++other) {
                    if (TargetBuilding(base + other) == target) {
                        ResetUnitGroup(player, other);
                    }
                }
            }
            continue;
        }
        std::int32_t attackers = 0;
        for (std::uint32_t other = kFirstGroup; other <= kLastGroup; ++other) {
            if (TargetBuilding(base + other) != 0) {
                attackers += (&g_aiMapWorld.get()->active_settler_counts[0][0])[base + other];
            }
        }
        // (written so that an unordered comparison would reset)
        const double strength = static_cast<double>(attackers) * static_cast<double>(ratio);
        if (strength >= static_cast<double>(enemies)) {
            continue;
        }
        for (std::uint32_t other = kFirstGroup; other <= kLastGroup; ++other) {
            const std::uint32_t otherTarget = TargetBuilding(base + other);
            if (otherTarget == target) {
                LogDebugString(texts::kAiGlobalAttackReset, player, other, otherTarget);
                ResetUnitGroup(player, other);
            }
        }
    }
}

// 0x594f70: A random point within 63 tiles of a settler (on the map), where the military AI sends a thief.
std::uint32_t AI_RandomPointNearSettler(std::uint32_t settler, std::int32_t* x, std::int32_t* y) {
    return RandomPointNear(settler, x, y, kNearMask);
}

// 0x5952d0: A random point within 127 tiles of a settler (on the map), where the military AI sends a geologist that
// found no mountain.
std::uint32_t AI_RandomPointNearSettlerFar(std::uint32_t settler, std::int32_t* x, std::int32_t* y) {
    return RandomPointNear(settler, x, y, kFarMask);
}

// 0x594e70: Sends a computer player's thieves out to random places near them (away from enemy soldiers), six per call;
// the next call goes on where this one stopped. Original quirk, kept: a place found by the fifth try is dropped.
void AI_SendThieves(std::uint32_t player) {
    std::uint32_t& cursor = g_aiGroupOrders.get().thief_cursors[player];
    std::uint32_t thief = cursor;
    if (thief != 0) {
        const layout::Settler& record = SettlerAt(g_aiMapWorld, thief);
        if (record.art != SettlerType::Thief || record.owner != player) {
            thief = 0;
        }
    }
    if (thief == 0) {
        thief = g_aiMapWorld.get()->players[player].settler_lists[Value(SettlerType::Thief)];
    }
    if (static_cast<std::int32_t>(thief) <= 0) {
        return;
    }
    std::int32_t x = 0;
    std::int32_t y = 0;
    for (int sent = 1;; ++sent) {
        SendToSafePoint(&AI_RandomPointNearSettler, player, thief, x, y);
        thief = SettlerAt(g_aiMapWorld, thief).next;
        if (sent >= kThievesPerCall) {
            cursor = thief;
            return;
        }
        if (thief == 0) {
            return;
        }
    }
}

// 0x595050: Sends a computer player's free geologists to the nearest mountain (or, without one, to a random place),
// every 7th call.
void AI_SendGeologists(std::uint32_t player) {
    std::uint32_t& calls = g_aiArmyState.get().geologist_timers[player];
    const auto count = static_cast<std::int32_t>(calls);
    calls = static_cast<std::uint32_t>(count + 1);
    if (count <= kGeologistCallInterval) {
        return;
    }
    calls = 0;
    std::uint32_t geologist = g_aiMapWorld.get()->players[player].settler_lists[Value(SettlerType::Geologist)];
    if (geologist == 0) {
        return;
    }
    std::int32_t x = 0;
    std::int32_t y = 0;
    do {
        const std::uint32_t bit = 1u << (geologist & 31);
        if (OrderWord(geologist) & bit) {
            if ((Random() & 0xffff) >= kStayBusyDraw) {
                geologist = SettlerAt(g_aiMapWorld, geologist).next;
                continue;
            }
            OrderWord(geologist) &= ~bit;
        }
        const layout::Settler& record = SettlerAt(g_aiMapWorld, geologist);
        const std::int32_t homeX = record.x;
        const std::int32_t homeY = record.y;
        g_aiEnemySearch = (Random() & 0xffff) > kShortSearchDraw ? kShortSearch : kLongSearch;
        // 0x59516a..0x5951cc: the nearest mountain tile by the sparse offsets.
        for (;;) {
            std::int32_t dx = 0;
            std::int32_t dy = 0;
            AI_NextSparseMapOffset(&g_aiEnemySearch.get(), &dx, &dy);
            if (dx == 0 && dy == 0) {
                break;  // offsets used up: the last point stays
            }
            x = dx + homeX;
            y = dy + homeY;
            ClampToMap(&x, &y);
            if (TileAt(g_aiMapWorld, x, y).terrain == kTerrainClassMountain) {
                break;
            }
        }
        if (TileAt(g_aiMapWorld, x, y).terrain == kTerrainClassMountain) {
            g_aiCommandSender->SendPatrolSettler(player, geologist, x, y);
            OrderWord(geologist) |= bit;
        } else {
            SendToSafePoint(&AI_RandomPointNearSettlerFar, player, geologist, x, y);
        }
        geologist = SettlerAt(g_aiMapWorld, geologist).next;
    } while (geologist != 0);
}

}  // namespace s3re::game

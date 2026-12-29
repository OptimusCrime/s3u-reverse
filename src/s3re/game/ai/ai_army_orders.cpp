// The military AI's orders (Rainer\CompMapWorkerAgent.cpp;
// re/computer_players.md "Army"): picking military buildings to gather at
// or attack, checking running attacks, and sending thieves and geologists.
// None of these range-check the player or group.
//
//   0x0058aa70 AI::NearestFreeInteriorMilitaryBuilding(player, x, y)
//              thiscall on g_aiEnemySearch, ret 0xc: among the player's
//              finished small / large towers, castles and barracks (owner
//              byte against the whole dword) that no unit group 1..9 of the
//              player patrols (AiGroupTarget patrol0 / patrol1)
//              and that are not at the border, the nearest to (x, y)
//              (TileDistance, signed, first on a tie) whose door area is
//              the area of (x, y), or any if that is 0; its id, else 0.
//              "At the border": AI::FreeTileArea 0x58b480 (-1 off the map)
//              gives an area other than the door's and not 0 at (bx - 18,
//              by), (bx + 18, by), (x - 9, by - 18) or (x + 9, by + 18)
//              (original quirk, kept: the last two use the searched x
//              instead of the building's).
//   0x0058acd0 AI::NearestInteriorMilitaryBuilding(player, x, y) thiscall
//              on g_aiEnemySearch, ret 0xc: the same search without the
//              group patrol check and without the area of (x, y): the
//              nearest interior one of those buildings (first on a tie).
//   0x0058af60 AI::FreeInteriorMilitaryBuildingNear_AlwaysNone(player, x, y)
//              thiscall on g_aiEnemySearch, ret 0xc: the same as
//              0x58aa70 for small / large towers and castles (no
//              barracks), but its best distance starts at 0 and a
//              building is kept only when TileDistance is below it
//              (signed): original bug, it always returns 0 (TileDistance
//              is never negative). Kept.
//   0x0058ae90 AI::FirstUnassignedMilitaryBuilding(player) thiscall on
//              g_aiEnemySearch (unused), ret 4: the first of the player's
//              small / large towers and castles (any buildup) whose bit
//              in g_aiGarrisonedBuildings (std::bitset<4000>; an id >=
//              4000 calls its _Xran 0x58b520, which throws) is clear and
//              that no group 1..9 of the player patrols; its id, else 0.
//   0x0058a7e0 AI::WeakestFrontierMilitaryBuilding(unused, player, region)
//              thiscall on g_aiEnemySearch, ret 0xc: among the player's
//              finished small / large towers and castles whose door tile is
//              in the walk region `region` (a byte against the dword; any
//              region when region <= -1), those at the frontier, the one
//              with the fewest soldiers in its garrison chain (Building
//              +8, Settler::next; first on a tie, fewer than 5000); its
//              id, else 0. "Frontier": with r = 5 + the distance of map
//              offset 3500 / 4000 / 5000 (the territory radius of the
//              type), a tile on the map (AI::IsOnMap 0x572090 per tested
//              coordinate) at (bx - r, by), (bx + r, by), (bx - r/2, by -
//              r) or (bx + r/2, by + r) lies in another area than the door.
//   0x00594d40 AI::Mission56FinalAssault() (only from StartAttack 0x594080
//              in campaign mission 56): player 1's groups 1..9 all attack
//              the weakest frontier building of player 0 in the walk
//              region of player 1's start position (0x55b6e0): per group
//              the target words and steal flag are cleared, the census
//              target building set, CGameData::Random logged ("RANDOM_55
//              wert = %u" through sprintf and DebugLog), the attack delay
//              raised by 2200 - random % 550 and the group sent
//              (SendMoveGroup 0x590c80). EAX = 0 without a target, else
//              the last SendMoveGroup's (StartAttack returns it).
//   0x00594a10 AI::Army::CheckGroupTargets(player ECX, float ratio), ret 4:
//              per group 1..9 with a target building (census +4): a
//              defending group (census +0x194) is reset (AI::ResetUnitGroup
//              0x5930f0) once no enemy soldiers are within 135 of the
//              building (AI::CountEnemySoldiersNear 0x58a2c0); an attack
//              is reset when the building became the player's own; else,
//              after CountSpareSoldiers 0x592100 (its result unused), with
//              the enemies within 60 of the building: a stealing group
//              (+0x320) resets every group with that target when a tenth
//              of its members (unsigned) is below those enemies or below
//              the enemies within 60 of its first member; other groups
//              reset every group with that target unless the members of
//              all groups with a target times `ratio` reach the enemies
//              (x87: fild, fmul float, fcompp; done in double; an
//              unordered compare counts as below). Each case is logged
//              with sprintf and OutputDebugStringA ("Verteidigung ...",
//              "Attack building ... gehoert mir", "Tower steal ...",
//              "Reset global Attack ..."). EAX is not used by the caller.
//   0x00594f70 AI::RandomPointNearSettler(settler ECX, int* x EDX, int* y),
//   0x005952d0 AI::RandomPointNearSettlerFar, ret 4: x, then y, gets the
//              settler's position plus a random offset: a CGameData::Random
//              draw picks the sign (bit 0 set: negative), a second one the
//              size (its low word % 64, or % 128 for the far one); then
//              AI::ClampToMap 0x572050 (EAX = its result).
//   0x00594e70 AI::SendThieves(player ECX): continuing at the player's thief
//              cursor (g_aiGroupOrders +0x8e8 per player, used while it
//              names a thief of the player) or the head of the player's
//              thief list (Player::settler_lists[23]), up to six thieves go
//              to a random point within 63 tiles (0x594f70) without enemy
//              soldiers within 18 (0x58a2c0; up to five new points, but a
//              point found by the fifth is dropped, original quirk kept)
//              through SendMoveSettler 0x590a30. The cursor is stored only
//              after six thieves. EAX is not used by the caller.
//   0x00595050 AI::SendGeologists(player ECX): every 7th call (counter in
//              g_aiArmyState +0x4b4 per player) walks the player's
//              geologists (Player::settler_lists[22]). One whose bit in
//              g_aiGroupOrders' bitset is set stays busy unless a Random
//              draw's low word is below 1000 (then the bit is cleared).
//              Otherwise the search index g_aiEnemySearch becomes 5000
//              (500 if a Random low word is above 0x1000) and
//              AI::NextSparseMapOffset 0x58a250 tries points around the
//              geologist (clamped, 0x572050) until one is a mountain tile
//              (terrain 32); when the offsets run out (dx = dy = 0) the
//              last point stays. A mountain point: SendPatrolSettler
//              0x590af0 and the bit is set; otherwise a random point
//              within 127 tiles (0x5952d0) without enemies within 18, as
//              for the thieves, through SendMoveSettler. The point's
//              variables are not initialized by the original (only read
//              after a search step wrote them; ours start at 0).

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
#include "hooks.h"
#include "system/program.h"
#include "msvc6/format.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Bitset_Xran_596570(const void*, void*);  // msvc6/exceptions.cpp
void __fastcall Bitset_Xran_58b520(const void*, void*);  // msvc6/exceptions.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

using namespace ai;
using layout::kMapRowTiles;
using layout::kPlayers;

// Our replacements called here (S3RE_CALL, game/call.h).
bool __fastcall AI_IsOnMap(std::int32_t v);  // ai/ai_helpers.cpp
std::uint32_t __fastcall AI_ClampToMap(std::int32_t* x, std::int32_t* y);  // ai/ai_helpers.cpp
std::int32_t __fastcall AI_CountEnemySoldiersNear(void*, void*, std::uint32_t x, std::uint32_t y, std::uint32_t distance, std::uint32_t player);  // ai/ai_enemy_search.cpp
std::uint32_t __stdcall AI_ResetUnitGroup(std::uint32_t player, std::uint32_t group);  // ai/ai_site_queries.cpp
std::uint32_t __stdcall AI_FreeTileArea(std::int32_t x, std::int32_t y);  // ai/ai_helpers.cpp
std::uint32_t __stdcall AI_StartPositionWalkRegion(std::uint32_t player);  // ai/ai_census.cpp
void __fastcall AI_NextSparseMapOffset(std::int32_t* index, void*, std::int32_t* dx, std::int32_t* dy);  // ai/ai_land_queries.cpp
void __fastcall AI_SendMoveSettler(ai::AiCommandSender* self, void*, std::uint32_t player, std::uint32_t settler, std::uint32_t x, std::uint32_t y);  // ai/ai_commands.cpp
void __fastcall AI_SendMoveGroup(ai::AiCommandSender* self, void*, std::uint32_t player, std::uint32_t group, std::uint32_t x, std::uint32_t y);  // ai/ai_commands.cpp
void __fastcall AI_SendPatrolSettler(ai::AiCommandSender* self, void*, std::uint32_t player, std::uint32_t settler, std::uint32_t x, std::uint32_t y);  // ai/ai_commands.cpp

namespace {

constexpr std::uint32_t kGroupSlots = 100;
constexpr std::uint32_t kOrderBits = 32000;
constexpr std::uint32_t kGarrisonBits = 4000;         // g_aiGarrisonedBuildings is a std::bitset<4000>
constexpr std::uint32_t kFirstGroup = 1;
constexpr std::uint32_t kLastGroup = 9;
constexpr std::int32_t kFarthest = 0x7fffffff;
constexpr std::int32_t kMostSoldiers = 5000;          // WeakestFrontierMilitaryBuilding starts below this
constexpr std::int32_t kBorderStep = 18;              // NearestFreeInteriorMilitaryBuilding's probes
constexpr std::int32_t kBorderHalfStep = 9;
constexpr std::int32_t kFrontierMargin = 5;           // added to the territory radius
constexpr std::size_t kSmallTowerRadiusOffset = 3500;  // map offset whose distance is the territory radius
constexpr std::size_t kLargeTowerRadiusOffset = 4000;
constexpr std::size_t kCastleRadiusOffset = 5000;
constexpr std::uint32_t kAttacker = 1;                // mission 56: player 1 attacks player 0
constexpr std::uint32_t kDefender = 0;
constexpr std::uint32_t kAssaultDelay = 2200;         // + up to 549 less
constexpr std::uint32_t kAssaultDelaySpread = 550;
constexpr std::uint32_t kDefenceDistance = 135;       // CheckGroupTargets: a defence ends without enemies this close
constexpr std::uint32_t kAttackDistance = 60;
constexpr std::uint32_t kSafeDistance = 18;           // thieves and geologists go where no enemy is this close
constexpr int kPointTries = 5;
constexpr int kThievesPerCall = 6;
constexpr std::int32_t kGeologistCallInterval = 6;    // SendGeologists works every 7th call
constexpr std::uint16_t kStayBusyDraw = 1000;         // a busy geologist is freed when a draw is below this
constexpr std::uint16_t kShortSearchDraw = 0x1000;
constexpr std::int32_t kLongSearch = 5000;            // the first map offset searched
constexpr std::int32_t kShortSearch = 500;
constexpr std::uint32_t kNearMask = 63;               // RandomPointNearSettler: offsets 0..63
constexpr std::uint32_t kFarMask = 127;
constexpr std::size_t kTextBytes = 256;               // the original's stack buffers

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kTileDistance = 0x004ff320;          // TileDistance (stdcall)
constexpr std::uintptr_t kIsOnMap = 0x00572090;               // AI::IsOnMap (fastcall)
constexpr std::uintptr_t kClampToMap = 0x00572050;            // AI::ClampToMap (fastcall)
constexpr std::uintptr_t kFreeTileArea = 0x0058b480;          // AI::FreeTileArea (stdcall)
constexpr std::uintptr_t kNextSparseMapOffset = 0x0058a250;   // AI::NextSparseMapOffset (fastcall)
constexpr std::uintptr_t kCountEnemySoldiers = 0x0058a2c0;    // AI::CountEnemySoldiersNear (thiscall)
constexpr std::uintptr_t kStartPositionWalkRegion = 0x0055b6e0;  // AI::StartPositionWalkRegion (stdcall)
constexpr std::uintptr_t kWeakestFrontier = 0x0058a7e0;       // AI::WeakestFrontierMilitaryBuilding
constexpr std::uintptr_t kResetUnitGroup = 0x005930f0;        // AI::ResetUnitGroup (stdcall)
constexpr std::uintptr_t kRandomPointNear = 0x00594f70;       // AI::RandomPointNearSettler
constexpr std::uintptr_t kRandomPointFar = 0x005952d0;        // AI::RandomPointNearSettlerFar
constexpr std::uintptr_t kSendMoveSettler = 0x00590a30;       // AI::SendMoveSettler
constexpr std::uintptr_t kSendPatrolSettler = 0x00590af0;     // AI::SendPatrolSettler
constexpr std::uintptr_t kSendMoveGroup = 0x00590c80;         // AI::SendMoveGroup
constexpr std::uintptr_t kDebugLog = 0x00428720;              // DebugLog (cdecl)
constexpr std::uintptr_t kGarrisonXran = 0x0058b520;          // std::bitset::_Xran of g_aiGarrisonedBuildings (throws)

std::uint32_t Random() {
    return g_aiMapWorld->Random();
}

std::int32_t DistanceBetween(std::uint32_t x0, std::uint32_t y0, std::uint32_t x1, std::uint32_t y1) {
    return S3RE_CALL(kTileDistance, TileDistance)(x0, y0, x1, y1);
}

bool IsOnMap(std::int32_t v) {
    return S3RE_CALL(kIsOnMap, AI_IsOnMap)(v);
}

std::uint32_t ClampToMap(std::int32_t* x, std::int32_t* y) {
    return S3RE_CALL(kClampToMap, AI_ClampToMap)(x, y);
}

std::int32_t CountEnemySoldiersNear(std::uint32_t x, std::uint32_t y, std::uint32_t distance, std::uint32_t player) {
    return S3RE_CALL(kCountEnemySoldiers, AI_CountEnemySoldiersNear)(&g_aiEnemySearch.get(), nullptr, x, y, distance, player);
}

// AI::ResetUnitGroup is stdcall; the original sets ECX to g_aiGroupOrders.
void ResetUnitGroup(std::uint32_t player, std::uint32_t group) {
    using Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t player, std::uint32_t group);
    S3RE_CALL(kResetUnitGroup, AI_ResetUnitGroup)(player, group);
}

template <typename... Args>
void Format(char* text, const GameText& format, Args... args) {
    msvc6::Sprintf(text, format.c_str(), args...);
}

// sprintf into a stack buffer and OutputDebugStringA, as the original logs.
template <typename... Args>
void LogDebugString(const GameText& format, Args... args) {
    char text[kTextBytes];
    Format(text, format, args...);
    TellDebugger(text);
}

// A tile by its flat index x * 0x300 + y (wrapping like the original's
// address arithmetic).
const layout::Tile& TileAt(const CGameData* world, std::uint32_t x, std::uint32_t y) {
    return (&world->tiles[0][0])[x * kMapRowTiles + y];
}

const layout::Building& BuildingAt(const CGameData* world, std::uint32_t id) { return (&world->buildings[0])[id]; }
const layout::Settler& SettlerAt(const CGameData* world, std::uint32_t id) { return (&world->settlers[0])[id]; }

std::uint16_t& TargetBuilding(std::uint32_t index) {
    return (&g_aiCensus.get().group_target_buildings[0][0])[index];
}

// The bitset dword of a settler, checked like std::bitset (>= 32000: _Xran).
std::uint32_t& OrderWord(std::uint32_t settler) {
    std::uint32_t* bits = g_aiGroupOrders.get().settlers_with_orders;
    if (settler >= kOrderBits) {
        S3RE_CALL(0x00596570, msvc6::Bitset_Xran_596570)(bits, nullptr);  // std::bitset::_Xran (throws)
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
    const auto found = static_cast<std::uint32_t>(S3RE_CALL(kFreeTileArea, AI_FreeTileArea)(x, y));
    return found != area && found != 0;
}

// The three searches for an own military building away from the border
// (0x58aa70, 0x58acd0, 0x58af60: one body in the original, copied three
// times with these differences).
struct InteriorSearch {
    bool barracks;               // barracks count (not in 0x58af60)
    bool skipPatrolled;          // skip buildings a group patrols (not in 0x58acd0)
    std::int32_t startDistance;  // the best distance at the start
    bool samePointArea;          // keep only doors in the area of (x, y), or any if that is 0 (not in 0x58acd0)
};
constexpr InteriorSearch kNearestFreeSearch{true, true, kFarthest, true};  // 0x58aa70
constexpr InteriorSearch kNearestSearch{true, false, kFarthest, false};    // 0x58acd0
// 0x58af60: original bug, the best distance starts at 0 and only a smaller
// (negative) TileDistance would be kept, so it finds nothing.
constexpr InteriorSearch kAlwaysNoneSearch{false, true, 0, true};

std::uint32_t FindInteriorMilitaryBuilding(std::uint32_t player, std::uint32_t x, std::uint32_t y,
                                           const InteriorSearch& search) {
    // (0x58acd0 doesn't read the point's tile at all)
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
        case BuildingType::Castle:
            break;
        case BuildingType::Barracks:
            if (search.barracks) {
                break;
            }
            continue;
        default:
            continue;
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

// The dword of g_aiGarrisonedBuildings holding a building's bit, checked
// like std::bitset<4000> (>= 4000: _Xran 0x58b520, which throws).
std::uint32_t GarrisonWord(std::uint32_t building) {
    if (building >= kGarrisonBits) {
        S3RE_CALL(kGarrisonXran, msvc6::Bitset_Xran_58b520)(&g_aiGarrisonedBuildings.get(), nullptr);
    }
    return g_aiGarrisonedBuildings.get()[building >> 5];
}

// The territory radius of the military building types the frontier search
// knows (0x58a878..0x58a8a8), or false for other types.
bool TerritoryRadius(const CGameData* world, BuildingType type, std::int32_t& radius) {
    switch (type) {
    case BuildingType::SmallTower: radius = world->offsets[kSmallTowerRadiusOffset].distance; return true;
    case BuildingType::LargeTower: radius = world->offsets[kLargeTowerRadiusOffset].distance; return true;
    case BuildingType::Castle: radius = world->offsets[kCastleRadiusOffset].distance; return true;
    default: return false;
    }
}

// A tile in another area than `area` at (x, y) (only x is checked against
// the map; 0x58a8f6..0x58a9ea).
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

using PointFn = std::uint32_t(__fastcall*)(std::uint32_t settler, std::int32_t* x, std::int32_t* y);

// 0x594ec0..0x594f37 / 0x595226..0x59529d: a random point without enemy
// soldiers near it, and the settler sent there. After the first point up
// to five more are drawn; one found by the fifth is not used.
void SendToSafePoint(PointFn point, std::uint32_t player, std::uint32_t settler, std::int32_t& x,
                     std::int32_t& y) {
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

using NearestFreeFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t player, std::uint32_t x,
                                                 std::uint32_t y);
using NoArgFn = std::uint32_t(__fastcall*)(void* ecx, void* edx);
using PlayerFn = void(__fastcall*)(std::uint32_t player, void* edx);

std::uint32_t __fastcall AI_NearestFreeInteriorMilitaryBuilding(void* self, void* edx, std::uint32_t player,
                                                                std::uint32_t x, std::uint32_t y);
std::uint32_t __fastcall AI_WeakestFrontierMilitaryBuilding(void* self, void* edx, std::uint32_t unused,
                                                            std::uint32_t player, std::int32_t region);
std::uint32_t __fastcall AI_NearestInteriorMilitaryBuilding(void* self, void* edx, std::uint32_t player,
                                                            std::uint32_t x, std::uint32_t y);
std::uint32_t __fastcall AI_FreeInteriorMilitaryBuildingNear_AlwaysNone(void* self, void* edx,
                                                                        std::uint32_t player, std::uint32_t x,
                                                                        std::uint32_t y);
std::uint32_t __fastcall AI_FirstUnassignedMilitaryBuilding(void* self, void* edx, std::uint32_t player);
void __fastcall AI_Mission56FinalAssault(void* ecx, void* edx);
void __fastcall AI_Army_CheckGroupTargets(std::uint32_t player, void* edx, float ratio);
std::uint32_t __fastcall AI_RandomPointNearSettler(std::uint32_t settler, std::int32_t* x, std::int32_t* y);
std::uint32_t __fastcall AI_RandomPointNearSettlerFar(std::uint32_t settler, std::int32_t* x, std::int32_t* y);
void __fastcall AI_SendThieves(std::uint32_t player, void* edx);
void __fastcall AI_SendGeologists(std::uint32_t player, void* edx);

S3RE_HOOK(0x0058aa70, AI_NearestFreeInteriorMilitaryBuilding, decltype(&AI_NearestFreeInteriorMilitaryBuilding),
          Original_AI_NearestFreeInteriorMilitaryBuilding, AI_NearestFreeInteriorMilitaryBuilding);
S3RE_HOOK(0x0058acd0, AI_NearestInteriorMilitaryBuilding, decltype(&AI_NearestInteriorMilitaryBuilding), Original_AI_NearestInteriorMilitaryBuilding,
          AI_NearestInteriorMilitaryBuilding);
S3RE_HOOK(0x0058af60, AI_FreeInteriorMilitaryBuildingNear_AlwaysNone, decltype(&AI_FreeInteriorMilitaryBuildingNear_AlwaysNone),
          Original_AI_FreeInteriorMilitaryBuildingNear_AlwaysNone, AI_FreeInteriorMilitaryBuildingNear_AlwaysNone);
using FirstUnassignedFn = decltype(&AI_FirstUnassignedMilitaryBuilding);
S3RE_HOOK(0x0058ae90, AI_FirstUnassignedMilitaryBuilding, FirstUnassignedFn,
          Original_AI_FirstUnassignedMilitaryBuilding, AI_FirstUnassignedMilitaryBuilding);
using WeakestFrontierFn = decltype(&AI_WeakestFrontierMilitaryBuilding);
S3RE_HOOK(0x0058a7e0, AI_WeakestFrontierMilitaryBuilding, WeakestFrontierFn,
          Original_AI_WeakestFrontierMilitaryBuilding, AI_WeakestFrontierMilitaryBuilding);
S3RE_HOOK(0x00594d40, AI_Mission56FinalAssault, decltype(&AI_Mission56FinalAssault), Original_AI_Mission56FinalAssault, AI_Mission56FinalAssault);
using CheckTargetsFn = decltype(&AI_Army_CheckGroupTargets);
S3RE_HOOK(0x00594a10, AI_Army_CheckGroupTargets, CheckTargetsFn, Original_AI_Army_CheckGroupTargets,
          AI_Army_CheckGroupTargets);
S3RE_HOOK(0x00594f70, AI_RandomPointNearSettler, decltype(&AI_RandomPointNearSettler), Original_AI_RandomPointNearSettler,
          AI_RandomPointNearSettler);
S3RE_HOOK(0x005952d0, AI_RandomPointNearSettlerFar, decltype(&AI_RandomPointNearSettlerFar), Original_AI_RandomPointNearSettlerFar,
          AI_RandomPointNearSettlerFar);
S3RE_HOOK(0x00594e70, AI_SendThieves, decltype(&AI_SendThieves), Original_AI_SendThieves, AI_SendThieves);
S3RE_HOOK(0x00595050, AI_SendGeologists, decltype(&AI_SendGeologists), Original_AI_SendGeologists, AI_SendGeologists);

// Purpose: Finds the computer player's nearest military building inside
// its land (not at the border, not used by a unit group), as a unit
// group's patrol point.
std::uint32_t __fastcall AI_NearestFreeInteriorMilitaryBuilding(void* /*self*/, void* /*edx*/, std::uint32_t player,
                                                                std::uint32_t x, std::uint32_t y) {
    return FindInteriorMilitaryBuilding(player, x, y, kNearestFreeSearch);
}

// Purpose: Finds the computer player's nearest military building inside
// its land (not at the border), as the place a new attack's soldiers
// gather (StartAttack 0x594080).
std::uint32_t __fastcall AI_NearestInteriorMilitaryBuilding(void* /*self*/, void* /*edx*/, std::uint32_t player,
                                                            std::uint32_t x, std::uint32_t y) {
    return FindInteriorMilitaryBuilding(player, x, y, kNearestSearch);
}

// Purpose: Meant to find a free interior tower or castle near a point as a
// unit group's patrol point, but it never finds one (original bug, see
// the file header).
std::uint32_t __fastcall AI_FreeInteriorMilitaryBuildingNear_AlwaysNone(void* /*self*/, void* /*edx*/,
                                                                        std::uint32_t player, std::uint32_t x,
                                                                        std::uint32_t y) {
    return FindInteriorMilitaryBuilding(player, x, y, kAlwaysNoneSearch);
}

// Purpose: Finds the computer player's first tower or castle that has no
// garrison (and none on the way) and that no unit group patrols, so that
// a group can be sent to guard it.
std::uint32_t __fastcall AI_FirstUnassignedMilitaryBuilding(void* /*self*/, void* /*edx*/, std::uint32_t player) {
    for (std::uint32_t id = 1; id < g_aiMapWorld.get()->building_high_water + 1; ++id) {
        const layout::Building& building = BuildingAt(g_aiMapWorld, id);
        if (building.owner != player) {
            continue;
        }
        switch (building.art) {
        case BuildingType::SmallTower:
        case BuildingType::LargeTower:
        case BuildingType::Castle:
            break;
        default:
            continue;
        }
        if ((GarrisonWord(id) & (1u << (id & 31))) != 0 || UsedByGroup(player, id)) {
            continue;
        }
        return id;
    }
    return 0;
}

// Purpose: Finds the computer player's weakest guarded military building
// at the frontier (in a walk region), as the target of an attack by
// another player (mission 56) or the place to strengthen (StartAttack).
std::uint32_t __fastcall AI_WeakestFrontierMilitaryBuilding(void* /*self*/, void* /*edx*/, std::uint32_t /*unused*/,
                                                            std::uint32_t player, std::int32_t region) {
    std::int32_t fewest = kMostSoldiers;
    std::uint32_t result = 0;
    for (std::uint32_t id = 1; id < g_aiMapWorld.get()->building_high_water + 1; ++id) {
        const CGameData* world = g_aiMapWorld;
        const layout::Building& building = BuildingAt(world, id);
        if (building.owner != player || building.buildup != 0) {
            continue;
        }
        if (region > -1 && TileAt(world, building.door_x, building.door_y).walk_region !=
                               static_cast<std::uint32_t>(region)) {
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

// Purpose: The scripted final assault of campaign mission 56: all of
// player 1's unit groups attack player 0's weakest frontier building.
void __fastcall AI_Mission56FinalAssault(void* /*ecx*/, void* /*edx*/) {
    using RegionFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t player);
    const std::uint32_t region =
        S3RE_CALL(kStartPositionWalkRegion, AI_StartPositionWalkRegion)(kAttacker);
    const std::uint32_t target = S3RE_CALL(kWeakestFrontier, AI_WeakestFrontierMilitaryBuilding)(
        &g_aiEnemySearch.get(), nullptr, kAttacker, kDefender, static_cast<std::int32_t>(region));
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
        S3RE_CALL(kDebugLog, Hooked_DebugLog)(text);
        std::uint32_t& delay = g_aiArmyState.get().attack_delays[kAttacker][group];
        delay += kAssaultDelay - draw % kAssaultDelaySpread;
        const layout::Building& building = BuildingAt(g_aiMapWorld, target);
        g_aiCommandSender->SendMoveGroup(kAttacker, group, building.x, building.y);
    }
}

// Purpose: Ends a computer player's defences and attacks that are over or
// hopeless: a defence without enemies left, an attack on a building that
// is now its own, or one against more enemies than its soldiers (times
// `ratio`) can take.
void __fastcall AI_Army_CheckGroupTargets(std::uint32_t player, void* /*edx*/, float ratio) {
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
        // 0x594c9a: x87 (fild, fmul float, fcompp), in double; NaN resets.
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

// Purpose: A random point within 63 tiles of a settler (on the map), where
// the military AI sends a thief.
std::uint32_t __fastcall AI_RandomPointNearSettler(std::uint32_t settler, std::int32_t* x, std::int32_t* y) {
    return RandomPointNear(settler, x, y, kNearMask);
}

// Purpose: A random point within 127 tiles of a settler (on the map), where
// the military AI sends a geologist that found no mountain.
std::uint32_t __fastcall AI_RandomPointNearSettlerFar(std::uint32_t settler, std::int32_t* x, std::int32_t* y) {
    return RandomPointNear(settler, x, y, kFarMask);
}

// Purpose: Sends a computer player's thieves out to random places near them
// (away from enemy soldiers), six per call.
void __fastcall AI_SendThieves(std::uint32_t player, void* /*edx*/) {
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
        SendToSafePoint(S3RE_CALL(kRandomPointNear, AI_RandomPointNearSettler), player, thief, x, y);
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

// Purpose: Sends a computer player's free geologists to the nearest
// mountain (or, without one, to a random place), every 7th call.
void __fastcall AI_SendGeologists(std::uint32_t player, void* /*edx*/) {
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
    std::int32_t x = 0;  // (uninitialized in the original, see the file header)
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
            S3RE_CALL(kNextSparseMapOffset, AI_NextSparseMapOffset)(&g_aiEnemySearch.get(), &dx, &dx, &dy);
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
            SendToSafePoint(S3RE_CALL(kRandomPointFar, AI_RandomPointNearSettlerFar), player, geologist, x, y);
        }
        geologist = SettlerAt(g_aiMapWorld, geologist).next;
    } while (geologist != 0);
}

}  // namespace s3re::game

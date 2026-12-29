// The military AI's reaction to the world's events (Rainer\CompMapWorkerAgent.cpp;
// re/computer_players.md "Army"): AI::RunMilitary 0x58f990 calls
// ProcessWorldEvents first every time. The events are the world's ring
// CGameData::events (1000 entries, read / write index event_index; the
// game adds them, only this function reads them). Changes the simulation
// state (the ring's read index), so it is exact.
//
//   0x00590da0 AI::ProcessWorldEvents(): until the read index reaches the
//              write index (wrapping at 1000), per event {type, a, b, c}:
//    1, 5      a settler (a) of type b of player c is gone: its bit in
//              the army's settler bitset is cleared (std::bitset<32000>,
//              _Xran 0x596570 above), its entry as a hunter in player c's
//              hunter vector is erased, the first hunter after it in every
//              computer player's vector stops (target 0). A catapult (b =
//              41) is erased from c's catapult vector (logged "Delete
//              Catapult nr. ..." with the iterator, the vector's start and
//              end and its size through OutputDebugStringA; every computer
//              player's group 1..9 hunting it is reset, ResetUnitGroup
//              0x5930f0; original quirk, kept: after an erase the walk
//              still advances, so the moved-up entry is skipped). Any
//              other settler: each empty group 1..highest group of c is
//              reset and the highest group moved into it ("player: %d,
//              Army %d ist killed", ResetUnitGroup, MoveLastGroupInto
//              0x592240).
//    2         a building (a) is gone: its bit in g_aiGarrisonedBuildings
//              is cleared (_Xran 0x58b520 from 4000), and for every
//              computer player's group 1..9: a group attacking it is reset;
//              its home building and patrol buildings naming it become 0.
//    3         a building (a) changed hands from b to c: b's groups 1..9
//              drop it as home or patrol building. If c is a computer
//              player: its garrison is asked for (QueueChangeGarrison
//              0x590bb0, op 1); each of c's groups 0..9 that had it as
//              target loses the target, steal flag and delay; the first of
//              them, unless a group of c already patrols it, guards it
//              (gather position = the building, patrol building 0 = it,
//              home area = its door's area, home building = it), but only
//              when no group 1..9 has that home area yet (else its patrol
//              buildings become 0). Then every computer player's group
//              1..9 that attacked it loses target, steal flag and delay.
//    4         a building (a) of player b is attacked by c: if b is a
//              computer player, with the enemy soldiers within 30 of it
//              (CountEnemySoldiersNear 0x58a2c0) and CountSpareSoldiers
//              0x592100 (unused): when b's towers and castles (census)
//              exceed twice its highest group and c's soldiers three times
//              b's, or those enemies exceed twice b's soldiers, every
//              group 1..9 with members retreats into b's castle nearest
//              to its start (MilitaryBuildingNearestStart 0x58b1a0; none:
//              nothing; QueueChangeGarrison op 1; "Einigeln ...", defending,
//              delay + 2800 - r % 700); otherwise the nearest groups
//              (first members, TileDistance) among 1..highest group are
//              picked until their members reach the enemies (at most 21
//              rounds) and defend the building ("Defend Tower ...",
//              defending, delay + 100 - r % 25). Both clear the gather
//              building and countdown and the groups' patrols and steal
//              flags and send them (SendMoveGroup 0x590c80).
//    6         the areas changed: after the loop, every computer player's
//              group 0..9 gets home area 0 without a home building, else
//              the home building's door area.
//    other     logged "WRONG EVENT ..." through DebugLog.
//              The Random draws are logged "RANDOM_55 wert = %u" (DebugLog).
//              EAX is not used by the caller.
//   0x0058b1a0 AI::MilitaryBuildingNearestStart(player) thiscall (`this`
//              unused), ret 4: the player's finished castle nearest
//              (signed TileDistance from its start position, first on a
//              tie) if any; else the nearest large tower, else the nearest
//              small tower; 0 if none.

#include "game/world.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "hooks.h"
#include "system/program.h"
#include "msvc6/format.h"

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
using layout::kPlayers;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __stdcall AI_ResetUnitGroup(std::uint32_t player, std::uint32_t group);  // ai/ai_site_queries.cpp
std::int32_t __fastcall AI_MilitaryBuildingNearestStart(void*, void*, std::uint32_t player);  // below
std::int32_t __fastcall AI_CountEnemySoldiersNear(void*, void*, std::uint32_t x, std::uint32_t y, std::uint32_t distance, std::uint32_t player);  // ai/ai_enemy_search.cpp

namespace {

constexpr std::uint32_t kGroupSlots = 100;
constexpr std::uint32_t kFirstGroup = 1;
constexpr std::uint32_t kLastGroup = 9;
constexpr std::int32_t kFarthest = 0x7fffffff;
constexpr std::int32_t kComputerControlled = 2;
constexpr std::uint32_t kOrderBits = 32000;
constexpr std::uint32_t kGarrisonBits = 4000;
constexpr std::uint32_t kEventRing = 1000;
constexpr std::uint32_t kThreatDistance = 30;     // event 4: enemies counted around the building
constexpr std::uint32_t kDigInDelay = 2800;       // - up to 699
constexpr std::uint32_t kDigInDelaySpread = 700;
constexpr std::uint32_t kDefendDelay = 100;       // - up to 24
constexpr std::uint32_t kDefendDelaySpread = 25;
constexpr std::int32_t kDefendRounds = 20;        // the group picking runs at most 21 times
constexpr std::size_t kTextBytes = 256;

enum EventType : std::int32_t {
    kSettlerGone = 1,
    kBuildingGone = 2,
    kBuildingTaken = 3,
    kBuildingAttacked = 4,
    kSettlerRemoved = 5,  // handled like 1
    kAreasChanged = 6,
};

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kTileDistance = 0x004ff320;
constexpr std::uintptr_t kResetUnitGroup = 0x005930f0;
constexpr std::uintptr_t kQueueChangeGarrison = 0x00590bb0;
constexpr std::uintptr_t kSendMoveGroup = 0x00590c80;
constexpr std::uintptr_t kCountEnemySoldiers = 0x0058a2c0;
constexpr std::uintptr_t kNearestStartCastle = 0x0058b1a0;
constexpr std::uintptr_t kOrderXran = 0x00596570;
constexpr std::uintptr_t kGarrisonXran = 0x0058b520;
constexpr std::uintptr_t kDebugLog = 0x00428720;

std::uint32_t Random() {
    return g_aiMapWorld->Random();
}

std::int32_t DistanceBetween(std::uint32_t x0, std::uint32_t y0, std::uint32_t x1, std::uint32_t y1) {
    return S3RE_CALL(kTileDistance, TileDistance)(x0, y0, x1, y1);
}

using ArmyFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t player, std::uint32_t group);

void ResetUnitGroup(std::uint32_t player, std::uint32_t group) {
    S3RE_CALL(kResetUnitGroup, AI_ResetUnitGroup)(player, group);
}

void QueueChangeGarrison(std::uint32_t player, std::uint32_t building) {
    g_aiCommandSender->QueueChangeGarrison(player, building, 1);
}

void SendToBuilding(std::uint32_t player, std::uint32_t group, std::uint32_t building) {
    const layout::Building& record = (&g_aiMapWorld.get()->buildings[0])[building];
    g_aiCommandSender->SendMoveGroup(player, group, record.x, record.y);
}

template <typename... Args>
void Format(char* text, const GameText& format, Args... args) {
    msvc6::Sprintf(text, format.c_str(), args...);
}

template <typename... Args>
void LogDebugString(const GameText& format, Args... args) {
    char text[kTextBytes];
    Format(text, format, args...);
    TellDebugger(text);
}

template <typename... Args>
void LogDebugLog(const GameText& format, Args... args) {
    char text[kTextBytes];
    Format(text, format, args...);
    S3RE_CALL(kDebugLog, Hooked_DebugLog)(text);
}

std::uint32_t LoggedRandom() {
    const std::uint32_t draw = Random() & 0xffff;
    LogDebugLog(texts::kRandom55, draw);
    return draw;
}

const layout::Building& BuildingAt(std::uint32_t id) { return (&g_aiMapWorld.get()->buildings[0])[id]; }
const layout::Settler& SettlerAt(std::uint32_t id) { return (&g_aiMapWorld.get()->settlers[0])[id]; }

std::uint16_t DoorArea(std::uint32_t building) {
    const layout::Building& record = BuildingAt(building);
    return (&g_aiMapWorld.get()->tiles[0][0])[record.door_x * layout::kMapRowTiles + record.door_y].area;
}

bool IsComputer(std::uint32_t player) { return g_aiMapWorld.get()->players[player].active == kComputerControlled; }

std::int32_t ListLength(std::uint32_t index) { return (&g_aiMapWorld.get()->active_settler_counts[0][0])[index]; }

const layout::Settler& FirstMember(std::uint32_t index) {
    return SettlerAt((&g_aiMapWorld.get()->active_settlers[0][0][0])[index * kGroupSlots]);
}

// The census soldiers of a player, 0 if not playing (wrapping sums).
std::int32_t CensusSoldiers(std::uint32_t player) {
    if (g_aiMapWorld.get()->players[player].active == 0) {
        return 0;
    }
    const std::uint32_t* s = g_aiCensus.get().soldiers[player];
    return static_cast<std::int32_t>((s[6] + s[8] + s[7]) + (s[5] + s[4] + s[3]) + (s[2] + s[1] + s[0]));
}

std::uint16_t& CensusTarget(std::uint32_t index) { return (&g_aiCensus.get().group_target_buildings[0][0])[index]; }
std::uint8_t& Defending(std::uint32_t index) { return (&g_aiCensus.get().group_defending[0][0])[index]; }
std::uint32_t& AttackDelay(std::uint32_t index) { return (&g_aiArmyState.get().attack_delays[0][0])[index]; }
std::uint8_t& StealFlag(std::uint32_t index) { return (&g_aiGroupOrders.get().group_flags[0][0])[index]; }
AiGroupTarget& GroupTarget(std::uint32_t index) { return (&g_aiGroupOrders.get().group_targets[0][0])[index]; }

// 0x590de7..0x59109c: events 1 and 5.
void SettlerGone(std::uint32_t settler, std::int32_t type, std::uint32_t player) {
    AiGroupOrders& orders = g_aiGroupOrders.get();
    if (settler >= kOrderBits) {
        S3RE_CALL(kOrderXran, msvc6::Bitset_Xran_596570)(orders.settlers_with_orders, nullptr);
    }
    orders.settlers_with_orders[settler >> 5] &= ~(1u << (settler & 31));
    // 0x590e42..0x590e90: its own hunter entry erased
    AiHunterVector& own = g_aiHunterVectors.get()[player];
    const HunterEntry* const end = own.end;
    for (HunterEntry* at = own.begin; at < end; ++at) {
        if (at->hunter != settler) {
            continue;
        }
        const HunterEntry* const last = own.end;
        for (HunterEntry* next = at + 1; next != last; ++next) {
            next[-1] = *next;
        }
        --own.end;
        break;
    }
    // 0x590e96..0x590ef1: hunters after it stop
    for (std::uint32_t p = 0; p < kPlayers; ++p) {
        if (!IsComputer(p)) {
            continue;
        }
        const AiHunterVector& hunters = g_aiHunterVectors.get()[p];
        for (HunterEntry* entry = hunters.begin; entry < hunters.end; ++entry) {
            if (entry->target == settler) {
                entry->target = 0;
                break;
            }
        }
    }
    if (type == Value(SettlerType::Catapult)) {
        // 0x590efe..0x591031: erased from the catapult vector
        AiCatapultVector& catapults = g_aiCatapultVectors.get()[player];
        for (std::uint32_t* at = catapults.begin; at < catapults.end; ++at) {
            const std::uint32_t value = *at;
            if (value != settler) {
                continue;
            }
            const std::uint32_t size =
                catapults.begin == nullptr ? 0 : static_cast<std::uint32_t>(catapults.end - catapults.begin);
            LogDebugString(texts::kAiDeleteCatapult, value, at, catapults.begin, catapults.end, size);
            for (std::uint32_t p = 0; p < kPlayers; ++p) {
                if (!IsComputer(p)) {
                    continue;
                }
                for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
                    if (orders.group_targets[p][group].prey == *at) {
                        ResetUnitGroup(p, group);
                    }
                }
            }
            const std::uint32_t* const last = catapults.end;
            for (std::uint32_t* next = at + 1; next != last; ++next) {
                next[-1] = *next;
            }
            --catapults.end;  // (the walk goes on at at + 1: the moved-up entry is skipped)
        }
        return;
    }
    // 0x591036..0x59109c: empty groups dissolved
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        if (ListLength(player * kUnitGroups + group) != 0 ||
            static_cast<std::int32_t>(group) > orders.highest_group[player]) {
            continue;
        }
        LogDebugString(texts::kAiArmyKilled, player, group);
        ResetUnitGroup(player, group);
        orders.MoveLastGroupInto(player, group);
    }
}

// 0x5910a1..0x5911a3: event 2.
void BuildingGone(std::uint32_t building) {
    if (building >= kGarrisonBits) {
        S3RE_CALL(kGarrisonXran, msvc6::Bitset_Xran_58b520)(&g_aiGarrisonedBuildings.get(), nullptr);
    }
    g_aiGarrisonedBuildings.get()[building >> 5] &= ~(1u << (building & 31));
    AiGroupOrders& orders = g_aiGroupOrders.get();
    for (std::uint32_t p = 0; p < kPlayers; ++p) {
        if (!IsComputer(p)) {
            continue;
        }
        for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
            const std::uint32_t index = p * kUnitGroups + group;
            if (CensusTarget(index) == building) {
                ResetUnitGroup(p, group);
            }
            if (orders.home_buildings[p][group] == building) {
                orders.home_buildings[p][group] = 0;
            }
            AiGroupTarget& target = GroupTarget(index);
            if (target.patrol0 == building) {
                target.patrol0 = 0;
            }
            if (target.patrol1 == building) {
                target.patrol1 = 0;
            }
        }
    }
}

// 0x5911a8..0x5914bb: event 3.
void BuildingTaken(std::uint32_t building, std::uint32_t oldOwner, std::uint32_t newOwner) {
    AiGroupOrders& orders = g_aiGroupOrders.get();
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        const std::uint32_t index = oldOwner * kUnitGroups + group;
        std::uint16_t& home = (&orders.home_buildings[0][0])[index];
        if (home == building) {
            home = 0;
        }
        AiGroupTarget& target = GroupTarget(index);
        if (target.patrol0 == building) {
            target.patrol0 = 0;
        }
        if (target.patrol1 == building) {
            target.patrol1 = 0;
        }
    }
    if (IsComputer(newOwner)) {
        QueueChangeGarrison(newOwner, building);
        const std::uint32_t doorArea = DoorArea(building);
        bool patrolled = false;
        for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
            const AiGroupTarget& target = GroupTarget(newOwner * kUnitGroups + group);
            if (target.patrol0 == building || target.patrol1 == building) {
                patrolled = true;
                break;
            }
        }
        bool assigned = false;
        for (std::uint32_t group = 0; group < kUnitGroups; ++group) {
            const std::uint32_t index = newOwner * kUnitGroups + group;
            if (CensusTarget(index) != building) {
                continue;
            }
            bool keepPatrol = true;
            if (!assigned && !patrolled) {
                assigned = true;
                bool homeTaken = false;
                for (std::uint32_t other = kFirstGroup; other <= kLastGroup; ++other) {
                    if (orders.home_areas[newOwner][other] == doorArea) {
                        homeTaken = true;
                        break;
                    }
                }
                if (homeTaken) {
                    keepPatrol = false;
                } else {
                    const layout::Building& record = BuildingAt(building);
                    orders.gather_positions[newOwner][group].x = static_cast<std::int16_t>(record.x);
                    orders.gather_positions[newOwner][group].y = static_cast<std::int16_t>(record.y);
                    AiGroupTarget& target = GroupTarget(index);
                    target.patrol0 = static_cast<std::uint16_t>(building);
                    target.patrol1 = 0;
                    orders.home_areas[newOwner][group] = DoorArea(building);
                    orders.home_buildings[newOwner][group] = static_cast<std::uint16_t>(building);
                }
            }
            CensusTarget(index) = 0;
            if (!keepPatrol) {
                GroupTarget(index).patrol0 = 0;
                GroupTarget(index).patrol1 = 0;
            }
            StealFlag(index) = 0;
            AttackDelay(index) = 0;
        }
    }
    // 0x591445..0x5914b1: every computer player's attack on it ends
    for (std::uint32_t p = 0; p < kPlayers; ++p) {
        if (!IsComputer(p)) {
            continue;
        }
        for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
            const std::uint32_t index = p * kUnitGroups + group;
            if (CensusTarget(index) == building) {
                CensusTarget(index) = 0;
                StealFlag(index) = 0;
                AttackDelay(index) = 0;
            }
        }
    }
}

// 0x59167d..0x591806: event 4, every group with members retreats into the
// castle (or tower) nearest to the start.
void DigIn(std::uint32_t player) {
    const std::int32_t castle =
        S3RE_CALL(kNearestStartCastle, AI_MilitaryBuildingNearestStart)(&g_aiEnemySearch.get(), nullptr, player);
    if (castle <= 0) {
        return;
    }
    const auto refuge = static_cast<std::uint32_t>(castle);
    QueueChangeGarrison(player, refuge);
    AiGroupOrders& orders = g_aiGroupOrders.get();
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        const std::uint32_t index = player * kUnitGroups + group;
        if (ListLength(index) <= 0) {
            continue;
        }
        CensusTarget(index) = static_cast<std::uint16_t>(refuge);
        Defending(index) = 1;
        const std::uint32_t draw = LoggedRandom();
        AttackDelay(index) += kDigInDelay - draw % kDigInDelaySpread;
        g_aiArmyState.get().gather_countdowns[player] = 0;
        GroupTarget(index).patrol0 = 0;
        GroupTarget(index).patrol1 = 0;
        StealFlag(index) = 0;
        orders.gather_buildings[player] = 0;
        LogDebugString(texts::kAiDigIn, player, group, refuge);
        SendToBuilding(player, group, refuge);
    }
}

// 0x59180b..0x591a65: event 4, the nearest groups defend the building.
void DefendBuilding(std::uint32_t player, std::uint32_t building, std::int32_t enemies) {
    // (indexed by group 1..highest group, which the army keeps at most 9;
    // larger, the original's array would overlap other locals)
    bool chosen[2 * kUnitGroups] = {};
    std::int32_t members = 0;
    for (std::int32_t round = 0;; ++round) {
        std::int32_t nearest = kFarthest;
        std::uint32_t best = 0;
        for (std::int32_t group = 1; group <= g_aiGroupOrders.get().highest_group[player]; ++group) {
            const std::uint32_t index = player * kUnitGroups + static_cast<std::uint32_t>(group);
            if (ListLength(index) == 0 || chosen[group]) {
                continue;
            }
            const layout::Building& record = BuildingAt(building);
            const layout::Settler& first = FirstMember(index);
            const std::int32_t distance = DistanceBetween(record.x, record.y, first.x, first.y);
            if (distance < nearest) {
                nearest = distance;
                best = static_cast<std::uint32_t>(group);
            }
        }
        if (static_cast<std::int32_t>(best) > 0) {
            chosen[best] = true;
            members += ListLength(player * kUnitGroups + best);
        }
        if (members >= enemies || best == 0 || round >= kDefendRounds) {
            break;
        }
    }
    AiGroupOrders& orders = g_aiGroupOrders.get();
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        if (!chosen[group]) {
            continue;
        }
        const std::uint32_t index = player * kUnitGroups + group;
        CensusTarget(index) = static_cast<std::uint16_t>(building);
        Defending(index) = 1;
        GroupTarget(index).patrol0 = 0;
        GroupTarget(index).patrol1 = 0;
        StealFlag(index) = 0;
        const std::uint32_t draw = LoggedRandom();
        AttackDelay(index) += kDefendDelay - draw % kDefendDelaySpread;
        orders.gather_buildings[player] = 0;
        g_aiArmyState.get().gather_countdowns[player] = 0;
        LogDebugString(texts::kAiDefendTower, player, group, building);
        SendToBuilding(player, group, building);
    }
}

// 0x5914c0..0x591a65: event 4.
void BuildingAttacked(std::uint32_t building, std::uint32_t defender, std::uint32_t attacker) {
    if (!IsComputer(defender)) {
        return;
    }
    const layout::Building& record = BuildingAt(building);
    const std::int32_t enemies = S3RE_CALL(kCountEnemySoldiers, AI_CountEnemySoldiersNear)(&g_aiEnemySearch.get(), nullptr,
                                                                                record.x, record.y, kThreatDistance,
                                                                                defender);
    g_aiGroupOrders->CountSpareSoldiers(defender);  // (unused)
    const std::int32_t attackers = CensusSoldiers(attacker);
    const std::int32_t own = CensusSoldiers(defender);
    const std::int32_t highest = g_aiGroupOrders.get().highest_group[defender];
    const std::uint32_t* buildings = g_aiCensus.get().buildings[defender];
    const auto towers = static_cast<std::int32_t>(buildings[Value(BuildingType::Castle)] +
                                                  buildings[Value(BuildingType::LargeTower)] +
                                                  buildings[Value(BuildingType::SmallTower)]);
    const bool outnumbered = static_cast<std::int32_t>(static_cast<std::uint32_t>(highest) * 2) < towers &&
                             attackers > static_cast<std::int32_t>(static_cast<std::uint32_t>(own) * 3);
    if (outnumbered || enemies > static_cast<std::int32_t>(static_cast<std::uint32_t>(own) * 2)) {
        DigIn(defender);
    } else {
        DefendBuilding(defender, building, enemies);
    }
}

// 0x591b0e..0x591be7: event 6, the home areas follow the home buildings.
void RefreshHomeAreas() {
    AiGroupOrders& orders = g_aiGroupOrders.get();
    for (std::uint32_t p = 0; p < kPlayers; ++p) {
        if (!IsComputer(p)) {
            continue;
        }
        for (std::uint32_t group = 0; group < kUnitGroups; ++group) {
            const std::uint16_t home = orders.home_buildings[p][group];
            std::uint16_t& area = orders.home_areas[p][group];
            if (home == 0) {
                area = 0;
            } else if (area != DoorArea(home)) {
                area = DoorArea(home);
            }
        }
    }
}

}  // namespace

using NoArgFn = std::uint32_t(__fastcall*)(void* ecx, void* edx);

void __fastcall AI_ProcessWorldEvents(void* ecx, void* edx);
std::int32_t __fastcall AI_MilitaryBuildingNearestStart(void* self, void* edx, std::uint32_t player);

S3RE_HOOK(0x00590da0, AI_ProcessWorldEvents, decltype(&AI_ProcessWorldEvents), Original_AI_ProcessWorldEvents, AI_ProcessWorldEvents);
using NearestStartFn = decltype(&AI_MilitaryBuildingNearestStart);
S3RE_HOOK(0x0058b1a0, AI_MilitaryBuildingNearestStart, NearestStartFn, Original_AI_MilitaryBuildingNearestStart,
          AI_MilitaryBuildingNearestStart);

// Purpose: Lets the computer players react to what happened in the world
// since their last turn: dead settlers and catapults, lost, captured and
// attacked buildings, changed areas.
void __fastcall AI_ProcessWorldEvents(void* /*ecx*/, void* /*edx*/) {
    bool areasChanged = false;
    while (g_aiMapWorld.get()->event_index.write != g_aiMapWorld.get()->event_index.read) {
        CGameData* world = g_aiMapWorld;
        const layout::Event& event = world->events[world->event_index.read];
        switch (event.type) {
        case kSettlerGone:
        case kSettlerRemoved:
            SettlerGone(static_cast<std::uint32_t>(event.a), event.b, static_cast<std::uint32_t>(event.c));
            break;
        case kBuildingGone:
            BuildingGone(static_cast<std::uint32_t>(event.a));
            break;
        case kBuildingTaken:
            BuildingTaken(static_cast<std::uint32_t>(event.a), static_cast<std::uint32_t>(event.b),
                          static_cast<std::uint32_t>(event.c));
            break;
        case kBuildingAttacked:
            BuildingAttacked(static_cast<std::uint32_t>(event.a), static_cast<std::uint32_t>(event.b),
                             static_cast<std::uint32_t>(event.c));
            break;
        case kAreasChanged:
            areasChanged = true;
            break;
        default: {
            const std::uint32_t read = world->event_index.read;
            LogDebugLog(texts::kAiWrongEvent, read, world->events[read].type, world->events[read].a,
                        world->events[read].b);
            break;
        }
        }
        layout::Ring1000Indices& index = g_aiMapWorld.get()->event_index;
        ++index.read;
        if (g_aiMapWorld.get()->event_index.read >= kEventRing) {
            g_aiMapWorld.get()->event_index.read = 0;
        }
    }
    if (areasChanged) {
        RefreshHomeAreas();
    }
}

// Purpose: The computer player's castle (else large, else small tower)
// nearest to its start position: where its unit groups retreat when it is
// attacked by a much stronger enemy.
std::int32_t __fastcall AI_MilitaryBuildingNearestStart(void* /*self*/, void* /*edx*/, std::uint32_t player) {
    const layout::Player& record = g_aiMapWorld.get()->players[player];
    const auto startX = static_cast<std::uint32_t>(record.start_x);
    const auto startY = static_cast<std::uint32_t>(record.start_y);
    std::int32_t nearest = kFarthest;
    std::int32_t result = 0;
    const auto search = [&](BuildingType type) {
        for (std::uint32_t id = 1; id < g_aiMapWorld.get()->building_high_water + 1; ++id) {
            const layout::Building& building = BuildingAt(id);
            if (building.owner != player || building.buildup != 0 || building.art != type) {
                continue;
            }
            const std::int32_t distance = DistanceBetween(startX, startY, building.x, building.y);
            if (distance < nearest) {
                nearest = distance;
                result = static_cast<std::int32_t>(id);
            }
        }
    };
    search(BuildingType::Castle);
    if (result > 0) {
        return result;
    }
    search(BuildingType::LargeTower);
    if (result < 1) {
        search(BuildingType::SmallTower);
    }
    return result;
}

}  // namespace s3re::game

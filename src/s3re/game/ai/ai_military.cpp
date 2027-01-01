// The computer players' military AI, its entry (Rainer\CompMapWorkerAgent.cpp; re/computer_players.md "Army"). Each call does
// one task, chosen by step counters (AiArmyState, g_aiCatapultHuntSteps): each counter counts every call it is reached,
// and restarts at 0 when it fires.

#include "game/ai/ai_army.h"
#include "game/ai/ai_army_attack.h"
#include "game/ai/ai_army_orders.h"
#include "game/ai/ai_battle_spells.h"
#include "game/ai/ai_census.h"
#include "game/ai/ai_census_settlers.h"
#include "game/ai/ai_enemy_search.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_site_queries.h"
#include "game/ai/ai_world_events.h"
#include "game/world.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "msvc6/range_errors.h"
#include "registration.h"
#include "system/program.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kPlayers;

namespace {

constexpr std::uint32_t kGroupSlots = 100;
constexpr std::uint32_t kFirstGroup = 1;
constexpr std::uint32_t kLastGroup = 9;
constexpr std::uint32_t kGarrisonBits = 4000;
constexpr std::size_t kTextBytes = 256;

// The counters' limits (the task runs when the old value is above them).
constexpr std::int32_t kCatapultHuntSteps = 50;
constexpr std::int32_t kThiefHuntSteps = 420;
constexpr std::int32_t kMageHuntSteps = 550;
constexpr std::int32_t kMilitarySteps = 150;
constexpr std::int32_t kDisbandSteps = 1100;
constexpr std::int32_t kSpellSteps = 75;
constexpr std::int32_t kRebuildSteps = 2000;
constexpr std::int32_t kRecruitSteps = 2800;
constexpr std::int32_t kSettlerCensusSteps = 1900;
constexpr std::uint32_t kSettlerCensusNextSlice = 1895;  // the counter while a census pass is not done
constexpr std::int32_t kBuildingCensusSteps = 700;

constexpr float kStrengthScale = 0.00390625f;    // 0x65a8dc: 1 / 256
constexpr std::int32_t kFightingPercent = 22;    // GroupFightingShareAbove: a group fights when more do
constexpr std::uint32_t kGarrisonReach = 65;     // a soldier below this distance asks for the garrison
constexpr std::uint32_t kSwordsmanGarrison = 5;  // QueueChangeGarrison op for a swordsman
constexpr std::uint32_t kBowmanGarrison = 3;
constexpr std::uint8_t kMilitarySite = 3;  // AI::SiteKindOf
constexpr std::uint32_t kBowmenDistance = 30;
constexpr std::uint16_t kPatrolSkipDraw = 5000;
constexpr std::uint32_t kStrayDelay = 35;   // - (r & 7)
constexpr std::uint32_t kTowerDelay = 500;  // - r % 125
constexpr std::uint32_t kTowerDelaySpread = 125;
constexpr std::int32_t kPatrolDelay = 10;  // + r1 % 16
constexpr std::uint8_t kPatrolSteps = 5;   // + r % 4

ai::AiGroupOrders* Army() { return &g_aiGroupOrders.get(); }
ai::AiAgentData* Census() { return &g_aiCensus.get(); }
void* EnemySearch() { return &g_aiEnemySearch.get(); }
ai::AiCommandSender* Sender() { return &g_aiCommandSender.get(); }

std::uint32_t Random() { return g_aiMapWorld->Random(); }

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

std::uint32_t LoggedRandom() {
    const std::uint32_t draw = Random() & 0xffff;
    char text[kTextBytes];
    Format(text, texts::kRandom55, draw);
    DebugLog(text);
    return draw;
}

const layout::Building& BuildingAt(std::uint32_t id) { return (&g_aiMapWorld.get()->buildings[0])[id]; }
const layout::Settler& SettlerAt(std::uint32_t id) { return (&g_aiMapWorld.get()->settlers[0])[id]; }
std::int32_t ListLength(std::uint32_t index) { return (&g_aiMapWorld.get()->active_settler_counts[0][0])[index]; }
std::uint16_t Member(std::uint32_t index, std::uint32_t k) {
    return (&g_aiMapWorld.get()->active_settlers[0][0][0])[index * kGroupSlots + k];
}
std::uint16_t& CensusTarget(std::uint32_t index) { return (&g_aiCensus.get().group_target_buildings[0][0])[index]; }
std::uint32_t& AttackDelay(std::uint32_t index) { return (&g_aiArmyState.get().attack_delays[0][0])[index]; }
AiGroupTarget& GroupTarget(std::uint32_t index) { return (&g_aiGroupOrders.get().group_targets[0][0])[index]; }

void SendToBuilding(std::uint32_t player, std::uint32_t group, std::uint32_t building) {
    const layout::Building& record = BuildingAt(building);
    Sender()->SendMoveGroup(player, group, record.x, record.y);
}

std::int32_t EnemyBowmenNear(const layout::Settler& settler, std::uint32_t player) {
    return AI_CountEnemyBowmenOnTerritoryNear(EnemySearch(), settler.x, settler.y, kBowmenDistance, player);
}

std::uint32_t NearestFreeInteriorBuilding(std::uint32_t player, std::uint32_t x, std::uint32_t y) {
    return AI_NearestFreeInteriorMilitaryBuilding(EnemySearch(), player, x, y);
}

// Counts a step counter up; true (and the counter restarted) when its old
// value was above the limit.
bool Fires(std::uint32_t& counter, std::int32_t limit) {
    const auto old = static_cast<std::int32_t>(counter);
    counter = static_cast<std::uint32_t>(old + 1);
    if (old <= limit) {
        return false;
    }
    counter = 0;
    return true;
}

// 0x58f9aa..0x58fa78: the reset request.
void ResetMilitary() {
    if (g_aiSkipMilitaryReset != 0) {
        g_aiSkipMilitaryReset = 0;
        return;
    }
    AI_Army_Reset(Army());
    AI_ArmyState_Reset(&g_aiArmyState.get());
    AI_ResetAgentData(Census());
    Sender()->InitBattleSpellSlots();
    for (std::uint32_t p = 0; p < kPlayers; ++p) {
        g_aiHunterVectors[p].clear();
        g_aiCatapultVectors[p].clear();
    }
    g_aiUnk7e7ccc = 0;
    g_aiUnk7e7cd0 = 0;
}

// 0x5906ba..0x590866: the upkeep.
void Upkeep(std::uint32_t player) {
    Army()->PruneHunters(player);
    AiArmyState& state = g_aiArmyState.get();
    if (Fires(state.disband_steps, kDisbandSteps)) {
        Army()->DisbandWeakGroups();
        return;
    }
    if (Fires(state.spell_steps[player], kSpellSteps)) {
        AI_CastBattleSpells(Army(), player);
        return;
    }
    if (Fires(state.rebuild_steps, kRebuildSteps) || g_aiRebuildSettlersPending != 0) {
        Army()->RebuildAssignedSettlers();
        g_aiRebuildSettlersPending = 0;
        return;
    }
    const auto recruit = static_cast<std::int32_t>(state.recruit_steps);
    state.recruit_steps = static_cast<std::uint32_t>(recruit + 1);
    const std::uint8_t settlersCounted = g_aiCensus.get().settlers_counted;
    if (recruit > kRecruitSteps) {
        state.recruit_steps = 0;
        if (settlersCounted != 0) {
            AI_RecruitGeologistsAndThieves(Army());
            return;
        }
    }
    if (Fires(state.settler_census_steps, kSettlerCensusSteps)) {
        AI_Census_CountSettlers(Census());
        if (g_aiCensus.get().settlers_counted == 0) {
            state.settler_census_steps = kSettlerCensusNextSlice;
        }
        return;
    }
    if (Fires(state.building_census_steps, kBuildingCensusSteps)) {
        AI_Census_CountBuildings(Census());
        return;
    }
    AiAgentData& census = g_aiCensus.get();
    if (census.buildings_counted != 0 && settlersCounted != 0 && census.unk002 != 0) {
        AI_Census_ComputeTeamStrength(Census());
        census.unk002 = 0;
    }
}

std::uint32_t& GarrisonWord(std::uint32_t building) { return g_aiGarrisonedBuildings.get()[building >> 5]; }

void CheckGarrisonIndex(std::uint32_t building) {
    if (building >= kGarrisonBits) {
        msvc6::ThrowBitsetPosition();
    }
}

// 0x58fe2c..0x58ff70: groups with a swordsman or bowman near the building
// ask for its garrison.
void CallGarrison(std::uint32_t player, std::uint32_t building) {
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        const std::uint32_t index = player * kUnitGroups + group;
        const std::int32_t length = ListLength(index);
        if (length < 2) {
            continue;
        }
        // the group's first swordsman or bowman
        std::int32_t found = -1;
        bool bowman = false;
        for (std::uint32_t k = 0; k < static_cast<std::uint32_t>(length); ++k) {
            const std::uint16_t member = Member(index, k);
            const std::uint8_t type = Value(SettlerAt(member).art);
            switch (type) {
            case Value(SettlerType::Swordsman1):
            case Value(SettlerType::Swordsman2):
            case Value(SettlerType::Swordsman3): found = member; break;
            case Value(SettlerType::Bowman1):
            case Value(SettlerType::Bowman2):
            case Value(SettlerType::Bowman3):
                found = member;
                bowman = true;
                break;
            default: continue;
            }
            break;
        }
        if (found < 0) {
            continue;
        }
        const layout::Settler& soldier = SettlerAt(static_cast<std::uint32_t>(found));
        const layout::Building& record = BuildingAt(building);
        if (TileDistance(record.x, record.y, soldier.x, soldier.y) >= kGarrisonReach) {
            continue;
        }
        Sender()->QueueChangeGarrison(player, building, bowman ? kBowmanGarrison : kSwordsmanGarrison);
        CheckGarrisonIndex(building);
        GarrisonWord(building) |= 1u << (building & 31);
    }
}

// 0x58fd33..0x58ffeb: the garrison check; true if a tower is unmanned.
bool CheckGarrisons(std::uint32_t player) {
    bool unmanned = false;
    for (std::uint32_t id = 1; id < g_aiMapWorld.get()->building_high_water + 1; ++id) {
        const layout::Building& building = BuildingAt(id);
        if (building.owner != player || building.buildup != 0) {
            continue;
        }
        if (ai::SiteKindOf(Value(building.art)) != kMilitarySite) {
            continue;
        }
        CheckGarrisonIndex(id);
        const std::uint32_t bit = 1u << (id & 31);
        if ((GarrisonWord(id) & bit) != 0) {
            continue;
        }
        const layout::Building& record = BuildingAt(id);
        if (record.garrison != 0) {
            CheckGarrisonIndex(id);
            GarrisonWord(id) |= bit;
            continue;
        }
        if (record.military.class1_coming != 0 || record.military.class2_coming != 0 ||
            record.military.class3_coming != 0) {
            CheckGarrisonIndex(id);
            GarrisonWord(id) |= bit;
        } else {
            CallGarrison(player, id);
        }
        CheckGarrisonIndex(id);
        if ((GarrisonWord(id) & bit) == 0) {
            unmanned = true;
            TellDebugger(texts::kAiTowerUnoccupied.c_str());
        }
    }
    return unmanned;
}

// 0x58fffc..0x590150: groups without a target renew their patrol point 0
// or go home.
void RenewPatrols(std::uint32_t player) {
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        const std::uint32_t index = player * kUnitGroups + group;
        if (ListLength(index) == 0 || CensusTarget(index) != 0) {
            continue;
        }
        const AiGroupTarget& target = GroupTarget(index);
        if (target.patrol0 != 0 && target.patrol1 == 0) {
            if (EnemyBowmenNear(SettlerAt(Member(index, 0)), player) != 0) {
                continue;
            }
            LogDebugString(texts::kAiRenewPatrolPoint0, player, group, target.patrol0);
            SendToBuilding(player, group, GroupTarget(index).patrol0);
        } else if (target.prey == 0) {
            using HomeFn = std::uint32_t (*)(void*, std::uint32_t player, std::uint32_t group);
            Army()->ReturnGroupHome(player, group);
        }
    }
}

// A group on patrol takes its next step.
void PatrolStep(std::uint32_t player, std::uint32_t group, std::uint8_t& steps) {
    const std::uint32_t index = player * kUnitGroups + group;
    const AiGroupTarget& target = GroupTarget(index);
    const auto flags = static_cast<std::int32_t>(static_cast<std::int8_t>(steps));
    char text[kTextBytes];
    std::uint32_t destination = 0;
    if ((flags & 1) != 0 && (flags & 2) != 0) {
        destination = target.patrol0;
        Format(text, texts::kAiNextPatrolPoint0Both, player, group, destination);
    } else if ((flags & 1) == 0 && (flags & 2) != 0) {
        destination = target.patrol0;
        Format(text, texts::kAiNextPatrolPoint0, player, group, destination);
    } else {
        destination = target.patrol1;
        // (quirk)
        Format(text, texts::kAiNextPatrolPoint1, player, group, static_cast<std::uint32_t>(target.patrol0));
    }
    if (static_cast<std::int32_t>(destination) > 0 && EnemyBowmenNear(SettlerAt(Member(index, 0)), player) == 0) {
        TellDebugger(text);
        SendToBuilding(player, group, destination);
    }
    steps = static_cast<std::uint8_t>(flags - 1);
    if (flags - 1 == 0) {
        GroupTarget(index).patrol0 = 0;
        GroupTarget(index).patrol1 = 0;
    }
}

// For a group whose patrol steps are 0; true if the call ends here.
bool StartPatrol(std::uint32_t player, std::uint32_t group, std::uint32_t towerTarget, std::uint8_t& steps) {
    const std::uint32_t index = player * kUnitGroups + group;
    const layout::Settler& first = SettlerAt(Member(index, 0));
    const std::uint32_t x = first.x;
    const std::uint32_t y = first.y;
    if ((&g_aiMapWorld.get()->tiles[0][0])[x * layout::kMapRowTiles + y].area == 0) {
        // Off its land, the group goes home.
        using HomeFn = std::uint32_t (*)(void*, std::uint32_t player, std::uint32_t group);
        Army()->ReturnGroupHome(player, group);
        const std::uint32_t draw = LoggedRandom();
        AttackDelay(index) += kStrayDelay - (draw & 7);
        return true;
    }
    AiGroupTarget& target = GroupTarget(index);
    if (target.patrol0 == 0) {
        if (target.patrol1 != 0) {
            return false;
        }
        if (static_cast<std::int32_t>(towerTarget) > 0) {
            target.patrol0 = static_cast<std::uint16_t>(towerTarget);
            TellDebugger(texts::kAiSendTroopToTower.c_str());
        } else if (group > 1 && (Random() & 0xffff) < kPatrolSkipDraw) {
            target.patrol0 =
                static_cast<std::uint16_t>(AI_FreeInteriorMilitaryBuildingNear_AlwaysNone(EnemySearch(), player, x, y));
        } else {
            target.patrol0 = static_cast<std::uint16_t>(NearestFreeInteriorBuilding(player, x, y));
        }
        if (target.patrol0 != 0) {
            // 0x59052d..0x5906b7: the new patrol point, then the call ends
            if (static_cast<std::int32_t>(towerTarget) > 0) {
                const std::uint32_t draw = LoggedRandom();
                AttackDelay(index) += kTowerDelay - draw % kTowerDelaySpread;
            } else {
                const std::int32_t span = static_cast<std::int32_t>((Random() & 0xffff) % 16) + kPatrolDelay;
                const std::uint32_t draw = LoggedRandom();
                AttackDelay(index) += static_cast<std::uint32_t>(span) - draw % static_cast<std::uint32_t>(span / 4);
            }
            if (EnemyBowmenNear(first, player) != 0) {
                return true;
            }
            LogDebugString(texts::kAiNewPatrolPoint0, player, group,
                           static_cast<std::uint32_t>(GroupTarget(index).patrol0));
            SendToBuilding(player, group, GroupTarget(index).patrol0);
            return true;
        }
    }
    if (target.patrol1 != 0) {
        return false;
    }
    target.patrol1 = static_cast<std::uint16_t>(NearestFreeInteriorBuilding(player, x, y));
    if (target.patrol1 != 0) {
        steps = static_cast<std::uint8_t>((Random() & 0xffff & 3) + kPatrolSteps);
    }
    return false;
}

// The patrols of groups 1..highest group.
void Patrol(std::uint32_t player, bool unmanned) {
    AiGroupOrders& orders = g_aiGroupOrders.get();
    for (std::int32_t g = 1; g <= orders.highest_group[player]; ++g) {
        const auto group = static_cast<std::uint32_t>(g);
        const std::uint32_t index = player * kUnitGroups + group;
        if (ListLength(index) == 0 || CensusTarget(index) != 0 || AttackDelay(index) != 0) {
            continue;
        }
        std::uint32_t towerTarget = 0;
        if (unmanned) {
            const auto tower = static_cast<std::int32_t>(AI_FirstUnassignedMilitaryBuilding(EnemySearch(), player));
            if (tower > 0) {
                const layout::Building& record = BuildingAt(static_cast<std::uint32_t>(tower));
                towerTarget = NearestFreeInteriorBuilding(player, record.x, record.y);
                TellDebugger(texts::kAiUnoccupiedTowerFound.c_str());
            }
        }
        std::uint8_t& steps = (&orders.patrol_steps[0][0])[index];
        if (steps != 0) {
            PatrolStep(player, group, steps);
        } else if (StartPatrol(player, group, towerTarget, steps)) {
            return;
        }
    }
}

// 0x58fb57..0x5904bc: the attack part.
void AttackPart(std::uint32_t player) {
    AiArmyState& state = g_aiArmyState.get();
    state.military_steps[player] = 0;
    // The strength / 256, rounded to a float.
    const auto ratio = static_cast<float>(static_cast<double>(g_aiMapWorld.get()->players[player].soldier_strength) *
                                          static_cast<double>(kStrengthScale));
    AI_ArmyState_TickAttackDelays(&state);
    AiGroupOrders& orders = g_aiGroupOrders.get();
    std::uint32_t& countdown = state.gather_countdowns[player];
    if (static_cast<std::int32_t>(countdown) > 0) {
        --countdown;
    }
    if (countdown == 0) {
        orders.gather_buildings[player] = 0;
    } else if (static_cast<std::int32_t>(orders.gather_buildings[player]) > 0) {
        for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
            const std::uint32_t index = player * kUnitGroups + group;
            if (ListLength(index) == 0 || CensusTarget(index) == 0) {
                continue;
            }
            LogDebugString(texts::kAiGathering, player, group, orders.gather_buildings[player]);
            SendToBuilding(player, group, orders.gather_buildings[player]);
        }
    }
    if (g_aiCensus.get().team_strength_valid == 0) {
        return;
    }
    AI_Army_CheckGroupTargets(player, ratio);
    if (orders.gather_buildings[player] == 0) {
        for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
            const std::uint32_t index = player * kUnitGroups + group;
            const std::uint32_t target = CensusTarget(index);
            if (target == 0) {
                continue;
            }
            if ((&orders.group_flags[0][0])[index] == 0) {
                if ((Army()->GroupFightingShareAbove(player, group, kFightingPercent) & 0xff) != 0) {
                    continue;
                }
            }
            LogDebugString(texts::kAiAttackOrSteal, player, group, target);
            SendToBuilding(player, group, target);
        }
    }
    AI_StartAttack(player, ratio);
    const bool unmanned = CheckGarrisons(player);
    Army()->AssignIdleUnits(player);
    RenewPatrols(player);
    AI_SendThieves(player);
    AI_SendGeologists(player);
    Patrol(player, unmanned);
}

}  // namespace

void AI_RunMilitary(CGameData* world, std::uint32_t player, s3re::game::MessageQueue* queue, std::uint32_t reset);

S3RE_FUNCTION(0x0058f990, AI_RunMilitary);
S3RE_METHOD(0x0055ec10, AttackAgent::Run);

// 0x58f990: The computer players' military turn: reacts to the world's events, then does one military task (hunts,
// attacks, garrisons, patrols, or upkeep such as counting the settlers), chosen by step counters.
void AI_RunMilitary(CGameData* world, std::uint32_t player, s3re::game::MessageQueue* queue, std::uint32_t reset) {
    if ((reset & 0xff) != 0) {
        ResetMilitary();
        return;
    }
    g_aiMapWorld = world;
    g_aiMilitaryQueue = queue;
    AI_ProcessWorldEvents(Sender());
    AiArmyState& state = g_aiArmyState.get();
    if (Fires(g_aiCatapultHuntSteps.get()[player], kCatapultHuntSteps)) {
        Army()->AttackEnemyCatapults(player);
        return;
    }
    if (Fires(state.thief_hunt_steps[player], kThiefHuntSteps)) {
        Army()->HuntEnemyThieves(player);
        return;
    }
    if (Fires(state.mage_hunt_steps[player], kMageHuntSteps)) {
        Army()->HuntEnemyMages(player);
        return;
    }
    const auto steps = static_cast<std::int32_t>(state.military_steps[player]);
    state.military_steps[player] = static_cast<std::uint32_t>(steps + 1);
    if (steps > kMilitarySteps) {
        AttackPart(player);
    } else {
        Upkeep(player);
    }
}

namespace {

// T_ATTACK_AGENT::Run's catch (...): log, then the exception goes on.
void RunMilitaryGuarded(MessageQueue* queue, std::uint32_t reset) {
    try {
        AI_RunMilitary(g_aiWorld, g_aiPlayerNumber, queue, reset);
    } catch (...) {
        DebugLog(texts::kAiFoeAttackException.c_str());
        throw;
    }
}

}  // namespace

// 0x55ec10: The attack agent's turn: runs the military AI for the current computer player.
void AttackAgent::Run() {
    RunMilitaryGuarded(g_aiPlayer.get()->message_queue, g_aiMilitaryResetRequest);
    g_aiMilitaryResetRequest = 0;
}

}  // namespace s3re::game

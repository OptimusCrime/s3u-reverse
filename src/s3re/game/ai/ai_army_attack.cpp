// The military AI's periodic attack work (Rainer\CompMapWorkerAgent.cpp; re/computer_players.md "Army"): attack delays,
// catapult hunts, hunters for enemy thieves and mages, recruiting geologists and thieves, and the decision to attack. All
// are called by AI::RunMilitary, each every so many steps. None range-check the player or group.

#include "game/ai/ai_soldier_access.h"
#include "game/ai/ai_army_attack.h"
#include "game/ai/ai_army_orders.h"
#include "game/ai/ai_census.h"
#include "game/ai/ai_enemy_search.h"
#include "game/ai/ai_map_queries.h"
#include "game/ai/ai_site_queries.h"
#include "game/records.h"
#include "game/world.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "registration.h"
#include "system/program.h"
#include "msvc6/format.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kPlayers;

namespace {

constexpr int kFirstGroup = 1;
constexpr int kLastGroup = 9;
constexpr int kFarthest = 0x7fffffff;
constexpr int kHumanPlayer = 1;  // Player::active
constexpr int kComputerControlled = 2;
constexpr int kCatapultHunters = 2;  // a group needs this many members to hunt a catapult
constexpr int kCatapultDelay = 70;   // - up to 16
constexpr int kCatapultDelaySpread = 17;
constexpr int kSettlersPerRecruit = 64;  // one geologist / thief per 64 other settlers (+1)
constexpr int kRecruitGeologists = 1;    // SendConvertCarriers kinds
constexpr int kRecruitThieves = 2;

// Callees, called through their S3.EXE addresses.
// a hunter after a target this close to the prey: nothing to do
constexpr int kHuntersNear = 4;
constexpr int kGroupHunters = 2;  // a group needs this many members to give a hunter
constexpr int kFinalAssaultMission = 56;
constexpr std::uint32_t kFinalAssaultTick = 81000;
constexpr int kMission70 = 70;  // player 2 attacks without the strength checks
constexpr int kMission70Player = 2;
constexpr int kMission72 = 72;
constexpr int kMission72Player = 1;
constexpr int kWarmUpCalls = 30;  // StartAttack does nothing in its first 31 calls
constexpr int kMinSoldiers = 15;
// a computer enemy without an active teammate counts below this
constexpr std::uint16_t kLonelyComputerDraw = 200;
constexpr float kAttackSoldierShare = 0.75f;  // 0x65a8f0
constexpr float kTeamStrengthMargin = 2.2f;   // 0x65a8ec
constexpr float kDefenderShare = 1.5f;        // 0x65a8e8
constexpr int kOutnumbering = 4;
constexpr int kAttackDistance = 60;  // enemies counted around the target
constexpr int kGatherCountdown = 15;
constexpr int kMaxAttackingGroups = 50;
constexpr int kAttackDelay = 2200;  // - up to 549
constexpr int kAttackDelaySpread = 550;
constexpr int kStealSurplus = 10;  // soldiers beyond the towers and castles needed to steal
constexpr int kStealReach = 120;
constexpr int kStealDelay = 900;  // - up to 224
constexpr int kStealDelaySpread = 225;
constexpr int kStealShare = 10;  // a tenth of the group must reach the defenders

// The economy area of the tile a settler stands on.
const layout::Area& AreaOfSettler(const CGameData* world, int settler) {
    const layout::Settler& record = SettlerAt(world, settler);
    const std::uint16_t area = (&world->tiles[0][0])[record.x * layout::kMapRowTiles + record.y].area;
    return world->areas[area];
}

const layout::Settler& FirstMember(const CGameData* world, int index) {
    return SettlerAt(world, (&world->active_settlers[0][0][0])[index * kGroupSlots]);
}

// 0x593214: one catapult of an enemy: hunted by the nearest group
// if it stands in the player's land, else the hunts for it end.
void HandleEnemyCatapult(int player, int catapult) {
    const CGameData* world = g_aiMapWorld;
    AiGroupOrders& orders = g_aiGroupOrders.get();
    const int base = player * kUnitGroups;
    if (AreaOfSettler(world, catapult).player != player) {
        for (int group = kFirstGroup; group <= kLastGroup; ++group) {
            if ((&orders.group_targets[0][0])[base + group].prey == catapult) {
                AI_ResetUnitGroup(player, group);
            }
        }
        return;
    }
    int nearest = kFarthest;
    int chosen = -1;
    for (int group = kFirstGroup; group <= kLastGroup; ++group) {
        const int index = base + group;
        world = g_aiMapWorld;
        if (ListLength(index) < kCatapultHunters || (&g_aiCensus.get().group_defending[0][0])[index] != 0) {
            continue;
        }
        const layout::Settler& first = FirstMember(world, index);
        const layout::Settler& target = SettlerAt(world, catapult);
        const int distance = TileDistance(target.x, target.y, first.x, first.y);
        if (distance < nearest) {
            nearest = distance;
            chosen = group;
        }
    }
    if (chosen <= 0) {
        return;
    }
    const int group = chosen;
    const int index = base + group;
    const int draw = LoggedRandom();
    (&g_aiArmyState.get().attack_delays[0][0])[index] += kCatapultDelay - draw % kCatapultDelaySpread;
    AiGroupTarget& groupTarget = (&orders.group_targets[0][0])[index];
    groupTarget.patrol0 = 0;
    groupTarget.patrol1 = 0;
    groupTarget.prey = static_cast<std::uint16_t>(catapult);
    (&orders.group_flags[0][0])[index] = 0;
    LogDebugString(texts::kAiCatapultFight, player, group, catapult);
    const layout::Settler& target = SettlerAt(g_aiMapWorld, catapult);
    g_aiCommandSender->SendMoveGroup(player, group, target.x, target.y);
}

// 0x592ec0 / 0x592f65..0x593009: ConvertCarriers orders in every
// area of the player while `count` is below the wanted number.
void Recruit(int player, int& count, int kind) {
    const int wanted = g_aiCensus.get().other_settlers[player] / kSettlersPerRecruit + 1;
    if (count >= wanted) {
        return;
    }
    for (int area = 1; area < g_aiMapWorld.get()->area_high_water + 1; ++area) {
        const layout::Area& record = g_aiMapWorld.get()->areas[area];
        if (record.player != player || record.settlers_by_type[Value(SettlerType::Carrier)] == 0) {
            continue;
        }
        const layout::Settler& carrier = SettlerAt(g_aiMapWorld, record.settlers_by_type[Value(SettlerType::Carrier)]);
        g_aiCommandSender->SendConvertCarriers(player, kind, wanted, carrier.x, carrier.y);
        count += wanted;
    }
}

// The soldier types SendHunter takes from a group.
bool IsHunterType(SettlerType type) {
    switch (type) {
    case SettlerType::Swordsman1:
    case SettlerType::Swordsman2:
    case SettlerType::Swordsman3:
    case SettlerType::Pikeman1:
    case SettlerType::Pikeman2:
    case SettlerType::Pikeman3:
    case SettlerType::Bowman1:
    case SettlerType::Bowman2:
    case SettlerType::Bowman3: return true;
    default: return false;
    }
}

// 0x593ad0 / AI::Army::HuntEnemyMages: the enemies' settlers of one list in the player's land get hunters.
void HuntEnemies(AiGroupOrders* self, int player, SettlerType type) {
    for (int other = 0; other < kPlayers; ++other) {
        const layout::Player& record = g_aiMapWorld.get()->players[other];
        if (record.active == 0 || other == player || record.team == g_aiMapWorld.get()->players[player].team) {
            continue;
        }
        if (record.active != kHumanPlayer) {
            if (!AI_TeamHasActivePlayer(other)) {
                continue;
            }
        }
        for (int prey = g_aiMapWorld.get()->players[other].settler_lists[Value(type)]; prey != 0;
             prey = SettlerAt(g_aiMapWorld, prey).next) {
            if (AreaOfSettler(g_aiMapWorld, prey).player == player) {
                self->SendHunter(player, prey);
            }
        }
    }
}

int CensusBuildings(int player, BuildingType type) { return g_aiCensus.get().buildings[player][Value(type)]; }

// Towers and castles of a player in the census.
int CensusTowers(int player) {
    return CensusBuildings(player, BuildingType::Castle) + CensusBuildings(player, BuildingType::LargeTower) +
           CensusBuildings(player, BuildingType::SmallTower);
}

int FindSpareGroup(int player, int building, int anyDelay) {
    return g_aiGroupOrders.get().FindSpareGroup(player, building, static_cast<std::uint8_t>(anyDelay));
}

void SendGroup(int player, int group, int building) {
    const layout::Building& record = BuildingAt(g_aiMapWorld, building);
    g_aiCommandSender->SendMoveGroup(player, group, record.x, record.y);
}

// 0x5941aa: the enemy to measure up to: -1 if none.
int ChooseEnemy(int player) {
    const int mission = g_campaignMission;
    int weakest = kFarthest;
    int enemy = -1;
    for (int other = 0; other < kPlayers; ++other) {
        const CGameData* world = g_aiMapWorld;
        if (world->players[other].active == 0 || world->players[other].team == world->players[player].team) {
            continue;
        }
        if (CensusTowers(other) <= 0 && CensusBuildings(other, BuildingType::Barracks) <= 0) {
            continue;
        }
        const int region = AI_StartPositionWalkRegion(other);
        if (region != AI_StartPositionWalkRegion(player)) {
            continue;
        }
        const bool scripted = (mission == kMission70 && player == kMission70Player) ||
                              (mission == kMission72 && player == kMission72Player);
        if (!scripted && g_aiMapWorld.get()->players[other].active != kHumanPlayer && !AI_TeamHasActivePlayer(other) &&
            (Random() & 0xffff) >= kLonelyComputerDraw) {
            continue;
        }
        const auto strength = static_cast<int>(g_aiCensus.get().team_strength[other]);
        if (strength < weakest) {
            weakest = strength;
            enemy = other;
        }
    }
    return enemy;
}

// 0x594428: an attack on the enemy's weakest frontier building
// (or its barracks), or a gathering first.
void LaunchAttack(int player, int enemy, float strength, bool enemyWithoutTowers) {
    const int region = AI_StartPositionWalkRegion(player);
    int target = AI_WeakestFrontierMilitaryBuilding(enemy, region);
    const layout::Building& weakest = BuildingAt(g_aiMapWorld, target);
    const auto defenders = AI_CountEnemySoldiersNear(weakest.x, weakest.y, kAttackDistance, player);
    // (written so that an unordered comparison would count as below)
    if (!(static_cast<double>(strength) * static_cast<double>(kDefenderShare) >= static_cast<double>(defenders))) {
        target = 0;
    }
    if (enemyWithoutTowers) {
        const int barracks = CensusBuildings(enemy, BuildingType::Barracks);
        if (barracks > 0 && g_aiGroupOrders->CountSpareGroups(player) >= barracks) {
            // 0x5944c1: the enemy's first finished barracks
            const CGameData* world = g_aiMapWorld;
            const int end = world->building_high_water + 1;
            for (int id = 1; id < end; ++id) {
                const layout::Building& building = BuildingAt(world, id);
                if (building.owner == enemy && building.buildup == 0 && building.art == BuildingType::Barracks) {
                    target = id;
                    break;
                }
            }
        }
    }
    g_aiGroupOrders->CountSpareGroups(player);    // (unused)
    g_aiGroupOrders->CountSpareSoldiers(player);  // (unused)
    int group = FindSpareGroup(player, target, 1);
    AiGroupOrders& orders = g_aiGroupOrders.get();
    if (target > 0) {
        const layout::Building& record = BuildingAt(g_aiMapWorld, target);
        const int gather = AI_NearestInteriorMilitaryBuilding(player, record.x, record.y);
        if (gather > 0) {
            orders.gather_buildings[player] = gather;
            g_aiArmyState.get().gather_countdowns[player] = kGatherCountdown;
        }
    }
    if (group == -1) {
        return;
    }
    for (int sent = 0; target > 0 && sent < kMaxAttackingGroups; ++sent) {
        const int index = player * kUnitGroups + group;
        (&g_aiCensus.get().group_target_buildings[0][0])[index] = static_cast<std::uint16_t>(target);
        AiGroupTarget& groupTarget = (&orders.group_targets[0][0])[index];
        groupTarget.patrol0 = 0;
        groupTarget.patrol1 = 0;
        (&orders.group_flags[0][0])[index] = 0;
        const int draw = LoggedRandom();
        (&g_aiArmyState.get().attack_delays[0][0])[index] += kAttackDelay - draw % kAttackDelaySpread;
        const int gather = orders.gather_buildings[player];
        if (gather == 0) {
            LogDebugString(texts::kAiStartAttack, player, group, target);
            SendGroup(player, group, target);
        } else {
            LogDebugString(texts::kAiStartGather, player, group, gather);
            SendGroup(player, group, orders.gather_buildings[player]);
        }
        group = FindSpareGroup(player, target, 1);
        if (group == -1) {
            return;
        }
    }
}

// 0x594702: a steal: a spare group goes for a weakly guarded
// enemy military building near it.
void TrySteal(int player, int mySoldiers) {
    const int surplus = mySoldiers - CensusTowers(player);
    if (surplus <= kStealSurplus) {
        return;
    }
    for (int id = 1; id < g_aiMapWorld.get()->building_high_water + 1; ++id) {
        const CGameData* world = g_aiMapWorld;
        const layout::Building& building = BuildingAt(world, id);
        const int owner = building.owner;
        if (owner == 0xff || building.buildup != 0) {
            continue;
        }
        if (AI_SiteKindOf(Value(building.art)) != GroundKind::Military) {
            continue;
        }
        world = g_aiMapWorld;
        const int active = world->players[owner].active;
        if (active == 0 || owner == player || world->players[owner].team == world->players[player].team) {
            continue;
        }
        if (active != kHumanPlayer && (Random() & 0xffff) >= kLonelyComputerDraw) {
            continue;
        }
        const int group = FindSpareGroup(player, id, 0);
        if (group == -1) {
            continue;
        }
        world = g_aiMapWorld;
        const int index = player * kUnitGroups + group;
        const layout::Settler& first = FirstMember(world, index);
        const layout::Building& target = BuildingAt(world, id);
        const layout::Tile* tiles = &world->tiles[0][0];
        if (tiles[target.door_x * layout::kMapRowTiles + target.door_y].walk_region !=
            tiles[first.x * layout::kMapRowTiles + first.y].walk_region) {
            continue;
        }
        if (TileDistance(first.x, first.y, target.x, target.y) > kStealReach) {
            continue;
        }
        const int defenders = AI_CountEnemySoldiersNear(target.x, target.y, kAttackDistance, player);
        if (ListLength(index) / kStealShare < defenders) {
            continue;
        }
        AiGroupOrders& orders = g_aiGroupOrders.get();
        (&g_aiCensus.get().group_target_buildings[0][0])[index] = static_cast<std::uint16_t>(id);
        AiGroupTarget& groupTarget = (&orders.group_targets[0][0])[index];
        groupTarget.patrol0 = 0;
        groupTarget.patrol1 = 0;
        (&orders.group_flags[0][0])[index] = 1;
        const int draw = LoggedRandom();
        (&g_aiArmyState.get().attack_delays[0][0])[index] += kStealDelay - draw % kStealDelaySpread;
        LogDebugString(texts::kAiStartSteal, player, group, id);
        SendGroup(player, group, id);
        return;
    }
}

}  // namespace

S3RE_METHOD(0x00594000, ai::AiArmyState::TickAttackDelays);
S3RE_METHOD(0x00593180, ai::AiGroupOrders::AttackEnemyCatapults);
S3RE_METHOD(0x005935b0, ai::AiGroupOrders::SendHunter);
S3RE_METHOD(0x00593ad0, ai::AiGroupOrders::HuntEnemyThieves);
S3RE_METHOD(0x00593bd0, ai::AiGroupOrders::HuntEnemyMages);

// 0x594000: Counts down the computer players' attack delays; a group whose delay runs out gives up its attack (or hunt)
// and is reset.
void ai::AiArmyState::TickAttackDelays() {
    for (int player = 0; player < kPlayers; ++player) {
        for (int group = kFirstGroup; group <= kLastGroup; ++group) {
            std::uint32_t& delay = attack_delays[player][group];
            if (static_cast<int>(delay) <= 0) {
                continue;
            }
            if (--delay == 0) {
                LogDebugString(texts::kAiAttackDelayReset, player, group);
                AI_ResetUnitGroup(player, group);
            }
        }
    }
}

// 0x593180: Sends a computer player's nearest unit group (of at least two, not defending) after each enemy catapult
// that stands in its land, and calls off the hunt for catapults that left it.
void ai::AiGroupOrders::AttackEnemyCatapults(int player) {
    for (int other = 0; other < kPlayers; ++other) {
        const layout::Player& record = g_aiMapWorld.get()->players[other];
        if (record.active == 0 || other == player || record.team == g_aiMapWorld.get()->players[player].team) {
            continue;
        }
        if (record.active != kHumanPlayer) {
            if (!AI_TeamHasActivePlayer(other)) {
                continue;
            }
        }
        for (const int catapult : g_aiCatapultVectors[other]) {
            HandleEnemyCatapult(player, catapult);
        }
    }
}

// 0x592e60: Has the computer players turn carriers into geologists and thieves, one of each per 64 settlers, once they
// have residences.
void AI_RecruitGeologistsAndThieves() {
    AiAgentData& census = g_aiCensus.get();
    for (int player = 0; player < kPlayers; ++player) {
        if (g_aiMapWorld.get()->players[player].active != kComputerControlled || census.buildings_counted == 0) {
            continue;
        }
        const std::uint32_t* buildings = census.buildings[player];
        if (static_cast<int>(buildings[Value(BuildingType::SmallResidence)]) <= 0 &&
            static_cast<int>(buildings[Value(BuildingType::MediumResidence)]) <= 0 &&
            static_cast<int>(buildings[Value(BuildingType::LargeResidence)]) <= 0) {
            continue;
        }
        Recruit(player, census.geologists[player], kRecruitGeologists);
        Recruit(player, census.thieves[player], kRecruitThieves);
    }
}

S3RE_FUNCTION(0x00592e60, AI_RecruitGeologistsAndThieves);

// 0x5935b0: Sends a hunter after an enemy thief or mage in a computer player's land: the hunter already after it, the
// nearest free one, or a soldier taken from a nearer unit group; nobody while another hunter's prey is within 4 tiles.
void ai::AiGroupOrders::SendHunter(int player, int prey) {
    std::vector<HunterEntry>& hunters = g_aiHunterVectors[player];
    int nearest = kFarthest;
    int freeHunter = 0;
    HunterEntry* freeEntry = nullptr;
    for (HunterEntry& entry : hunters) {
        const layout::Settler& target = SettlerAt(g_aiMapWorld, prey);
        if (entry.target == prey) {
            g_aiCommandSender->SendMoveSettler(player, entry.hunter, target.x, target.y);
            return;
        }
        if (entry.target != 0) {
            const layout::Settler& other = SettlerAt(g_aiMapWorld, entry.target);
            if (TileDistance(target.x, target.y, other.x, other.y) < kHuntersNear) {
                return;
            }
            continue;
        }
        const layout::Settler& hunter = SettlerAt(g_aiMapWorld, entry.hunter);
        const int distance = TileDistance(target.x, target.y, hunter.x, hunter.y);
        if (distance < nearest) {
            freeEntry = &entry;
            freeHunter = entry.hunter;
            nearest = distance;
        }
    }
    int nearestGroup = -1;
    for (int group = kFirstGroup; group <= kLastGroup; ++group) {
        const int index = player * kUnitGroups + group;
        const CGameData* world = g_aiMapWorld;
        if (ListLength(index) < kGroupHunters) {
            continue;
        }
        const layout::Settler& first = FirstMember(world, index);
        const layout::Settler& target = SettlerAt(world, prey);
        const int distance = TileDistance(target.x, target.y, first.x, first.y);
        if (distance < nearest) {
            nearest = distance;
            nearestGroup = group;
            freeHunter = 0;
        }
    }
    if (freeHunter > 0) {
        freeEntry->target = prey;
        const layout::Settler& target = SettlerAt(g_aiMapWorld, prey);
        g_aiCommandSender->SendMoveSettler(player, freeHunter, target.x, target.y);
        return;
    }
    if (nearestGroup <= 0) {
        return;
    }
    CGameData* world = g_aiMapWorld;
    const int index = player * kUnitGroups + nearestGroup;
    std::int32_t& length = (&world->active_settler_counts[0][0])[index];
    const int last = length - 1;
    std::uint16_t* members = &world->active_settlers[0][0][0] + index * kGroupSlots;
    // Original bug, kept: only the last member's type is tested, eleven times, instead of walking the members.
    if (!IsHunterType(SettlerAt(world, members[last]).art)) {
        return;
    }
    const int hunter = members[last];
    --length;
    const layout::Settler& target = SettlerAt(g_aiMapWorld, prey);
    g_aiCommandSender->SendMoveSettler(player, hunter, target.x, target.y);
    hunters.push_back(HunterEntry{hunter, prey});
}

// 0x593ad0: Sends hunters after enemy thieves in a computer player's land.
void ai::AiGroupOrders::HuntEnemyThieves(int player) { HuntEnemies(this, player, SettlerType::Thief); }

// 0x593bd0: Sends hunters after enemy mages in a computer player's land.
void ai::AiGroupOrders::HuntEnemyMages(int player) { HuntEnemies(this, player, SettlerType::Mage); }

// 0x594080: The computer player's decision to attack. The enemy is the weakest playing team within walking reach;
// strong enough (soldiers * ratio * 0.75 above the enemy's, or team strength * ratio above 2.2 times the enemy's, or
// more than 4 times the soldiers), it sends its spare unit groups against the enemy's weakest frontier building,
// gathering first. Else one group may steal a weakly guarded enemy building. The first 31 calls only count; missions
// 56, 70 and 72 have rules of their own.
void AI_StartAttack(int player, float ratio) {
    if (g_campaignMission == kFinalAssaultMission && g_gameTick >= kFinalAssaultTick) {
        AI_Mission56FinalAssault();
        return;
    }
    std::uint32_t& warmUp = g_aiArmyState.get().start_attack_calls;
    if (static_cast<int>(warmUp) <= kWarmUpCalls) {
        ++warmUp;
        return;
    }
    if (static_cast<int>(g_aiGroupOrders.get().gather_buildings[player]) > 0) {
        return;
    }
    const int mySoldiers = CensusSoldiers(player);
    if (mySoldiers < kMinSoldiers) {
        return;
    }
    const int enemy = ChooseEnemy(player);
    int enemySoldiers = 0;
    bool enemyWithoutTowers = false;
    if (enemy > -1) {
        enemySoldiers = CensusSoldiers(enemy);
        enemyWithoutTowers = CensusTowers(enemy) == 0;
    }
    // A group already attacking: nothing new.
    for (int group = kFirstGroup; group <= kLastGroup; ++group) {
        const int index = player * kUnitGroups + group;
        if ((&g_aiCensus.get().group_target_buildings[0][0])[index] != 0 &&
            (&g_aiCensus.get().group_defending[0][0])[index] == 0) {
            return;
        }
    }
    if (enemySoldiers <= 0 || enemy <= -1) {
        TrySteal(player, mySoldiers);
        return;
    }
    // The comparisons are in the original's order, in double.
    const double strength = static_cast<double>(mySoldiers) * static_cast<double>(ratio);
    const auto strengthFloat = static_cast<float>(strength);
    const auto ownTeam = static_cast<int>(g_aiCensus.get().team_strength[player]);
    const auto enemyTeam = static_cast<int>(g_aiCensus.get().team_strength[enemy]);
    const int mission = g_campaignMission;
    bool attack = !(static_cast<double>(enemySoldiers) >= strength * static_cast<double>(kAttackSoldierShare));
    attack = attack || !(static_cast<double>(enemyTeam) * static_cast<double>(kTeamStrengthMargin) >=
                         static_cast<double>(ownTeam) * static_cast<double>(ratio));
    attack = attack || mySoldiers > enemySoldiers * kOutnumbering;
    if (!attack) {
        if (mission == kMission70) {
            attack = player == kMission70Player && mySoldiers >= enemySoldiers;
        } else if (mission == kMission72) {
            attack = player == kMission72Player;
        }
    }
    if (attack) {
        LaunchAttack(player, enemy, strengthFloat, enemyWithoutTowers);
    } else {
        TrySteal(player, mySoldiers);
    }
}

S3RE_FUNCTION(0x00594080, AI_StartAttack);

}  // namespace s3re::game

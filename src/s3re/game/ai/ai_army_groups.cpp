// The military AI's unit-group bookkeeping on the army object g_aiGroupOrders (Rainer\CompMapWorkerAgent.cpp;
// AiGroupOrders in ai_layout.h, re/computer_players.md "Army"). A computer player's soldiers are kept in the unit groups
// 1..9 of the world's settler lists (CGameData::active_settlers / active_settler_counts, index player * 10 + group); the
// army object holds per group its home area, target, gather position and mage count, and a bit for every settler with
// orders. None of these range-check the player or group.

#include "game/ai/ai_army.h"
#include "game/ai/ai_army_groups.h"
#include "game/ai/ai_building_queries.h"
#include "game/ai/ai_enemy_search.h"
#include "game/ai/ai_site_queries.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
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
#include <iterator>
#include <string>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kPlayers;

namespace {

constexpr std::uint32_t kGroupSlots = 100;   // settlers per unit group list
constexpr std::uint32_t kOrderBits = 32000;  // the settler bitset's size
constexpr std::uint32_t kFirstGroup = 1;     // group 0 is the senders' scratch group
constexpr std::uint32_t kLastGroup = 9;
constexpr std::int32_t kGroupSizeStep = 5;      // AssignSoldier grows, MoveLastGroupInto shrinks by this
constexpr std::int32_t kSmallestGroupSize = 7;  // MoveLastGroupInto doesn't shrink below this
constexpr std::int32_t kLargestGroupSize = 100;
constexpr std::int32_t kMageLimit = 100;         // AssignMage: groups with fewer mages than this
constexpr std::uint32_t kMageGroupLength = 98;   // AssignMage: groups below this many members
constexpr std::int32_t kComputerControlled = 2;  // Player::active of a computer player
constexpr std::uint32_t kBowmenDistance = 30;    // ReturnGroupHome: enemy bowmen this close keep the group
constexpr std::int32_t kNoArea = -1;
constexpr std::int32_t kFarthest = 0x7fffffff;
constexpr std::size_t kCenterTextBytes = 256;

// A unit group's list length and members in the world (flat index player *
// 10 + group, not range-checked).
std::int32_t& ListLength(CGameData* world, std::uint32_t index) { return (&world->active_settler_counts[0][0])[index]; }

std::uint16_t* ListMembers(CGameData* world, std::uint32_t index) {
    return &world->active_settlers[0][0][0] + index * kGroupSlots;
}

// The bitset's dword holding `settler`'s bit, checked like std::bitset's
// test/set/reset: an index >= 32000 calls _Xran first (it throws; in the
// emulator it is probed and returns).
std::uint32_t& OrderWord(std::uint32_t* bits, std::uint32_t settler) {
    if (settler >= kOrderBits) {
        msvc6::ThrowBitsetPosition();
    }
    return bits[settler >> 5];
}

std::uint32_t OrderMask(std::uint32_t settler) { return 1u << (settler & 31); }

// The player's spare groups, by pairing groups with the same home area. `unpicked` starts as "has members"; a pass picks
// the first unpicked group that isn't spare (its home area becomes the pass's area) and marks every second later unpicked
// group of that area spare; passes repeat while one picks or matches anything.
// picks or matches anything.
void FindSpareGroups(const AiGroupOrders* self, CGameData* world, std::uint32_t player, bool (&spare)[kUnitGroups]) {
    bool unpicked[kUnitGroups] = {};
    for (bool& flag : spare) {
        flag = false;
    }
    const std::uint32_t base = player * kUnitGroups;
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        if (static_cast<std::uint32_t>(ListLength(world, base + group)) > 0) {
            unpicked[group] = true;
        }
    }
    const std::uint16_t* homeAreas = &self->home_areas[0][0] + base;
    bool changed = false;
    do {
        std::int32_t area = kNoArea;
        bool markNext = true;
        changed = false;
        for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
            if (!unpicked[group]) {
                continue;
            }
            if (area == kNoArea && !spare[group]) {
                area = homeAreas[group];
                unpicked[group] = false;
                changed = true;
            } else if (homeAreas[group] == area) {
                if (markNext) {
                    spare[group] = true;
                }
                markNext = !markNext;
                changed = true;
            }
        }
    } while (changed);
}

std::uint16_t& TargetBuilding(std::uint32_t index) { return (&g_aiCensus.get().group_target_buildings[0][0])[index]; }

// Clears the members' order bits, empties the list and moves the highest group into the slot.
void DisbandGroup(std::uint32_t player, std::uint32_t group) {
    AiGroupOrders& orders = g_aiGroupOrders.get();
    const std::uint32_t index = player * kUnitGroups + group;
    CGameData* world = g_aiMapWorld;
    for (std::uint32_t k = 0; k < static_cast<std::uint32_t>(ListLength(world, index)); ++k) {
        const std::uint32_t member = ListMembers(world, index)[k];
        OrderWord(orders.settlers_with_orders, member) &= ~OrderMask(member);
        world = g_aiMapWorld;
    }
    ListLength(world, index) = 0;
    orders.MoveLastGroupInto(player, group);
}

// A swordsman or pikeman of any level: a group without one is disbanded.
bool IsMeleeSoldier(SettlerType type) {
    switch (type) {
    case SettlerType::Swordsman1:
    case SettlerType::Swordsman2:
    case SettlerType::Swordsman3:
    case SettlerType::Pikeman1:
    case SettlerType::Pikeman2:
    case SettlerType::Pikeman3: return true;
    default: return false;
    }
}

}  // namespace

AiGroupOrders* AI_Army_Army(AiGroupOrders* self);
AiArmyState* AI_ArmyState_ArmyState(AiArmyState* self);

S3RE_FUNCTION(0x00591c10, AI_Army_Army);
S3RE_FUNCTION(0x00593f40, AI_ArmyState_ArmyState);
S3RE_METHOD(0x00591fb0, ai::AiGroupOrders::CountSpareGroups);
S3RE_METHOD(0x00592100, ai::AiGroupOrders::CountSpareSoldiers);
S3RE_METHOD(0x00592240, ai::AiGroupOrders::MoveLastGroupInto);
S3RE_METHOD(0x005926e0, ai::AiGroupOrders::AssignMage);
S3RE_METHOD(0x00592820, ai::AiGroupOrders::AssignSoldier);
S3RE_METHOD(0x00592bf0, ai::AiGroupOrders::DisbandWeakGroups);
S3RE_METHOD(0x005923e0, ai::AiGroupOrders::FindSpareGroup);
S3RE_METHOD(0x00591c40, ai::AiGroupOrders::RebuildAssignedSettlers);
S3RE_METHOD(0x00593cd0, ai::AiGroupOrders::AssignIdleUnits);
S3RE_METHOD(0x00592620, ai::AiGroupOrders::ReturnGroupHome);

// 0x591c10: Builds the computer players' army object at program start.
AiGroupOrders* AI_Army_Army(AiGroupOrders* self) {
    for (std::uint32_t& bits : self->settlers_with_orders) {  // the bitset's constructor
        bits = 0;
    }
    AI_Army_Reset(self);
    return self;
}

// 0x593f40: Builds the computer players' attack timers object at program start.
AiArmyState* AI_ArmyState_ArmyState(AiArmyState* self) {
    AI_ArmyState_Reset(self);
    return self;
}

// 0x591fb0: How many of a computer player's unit groups could join an attack (groups that share their home area with
// another group and are at least half full), for the decision to start one.
std::uint32_t ai::AiGroupOrders::CountSpareGroups(std::uint32_t player) {
    CGameData* world = g_aiMapWorld;
    bool spare[kUnitGroups];
    FindSpareGroups(this, world, player, spare);
    const std::int32_t half = group_size[player] / 2;
    std::uint32_t count = 0;
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        const std::uint32_t index = player * kUnitGroups + group;
        if (spare[group] && TargetBuilding(index) == 0 && ListLength(world, index) >= half) {
            ++count;
        }
    }
    return count;
}

// 0x592100: How many soldiers a computer player has in spare unit groups (groups sharing their home area with another
// one, without a target), to weigh an attack.
std::uint32_t ai::AiGroupOrders::CountSpareSoldiers(std::uint32_t player) {
    CGameData* world = g_aiMapWorld;
    bool spare[kUnitGroups];
    FindSpareGroups(this, world, player, spare);
    std::uint32_t soldiers = 0;
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        const std::uint32_t index = player * kUnitGroups + group;
        if (spare[group] && TargetBuilding(index) == 0) {
            soldiers += static_cast<std::uint32_t>(ListLength(world, index));
        }
    }
    return soldiers;
}

// 0x592240: Fills the slot of a dissolved unit group with the computer player's highest group, so that the groups in
// use stay numbered 1..n, and lets new groups be a little smaller. The home area, gather position and mage count stay.
void ai::AiGroupOrders::MoveLastGroupInto(std::uint32_t player, std::uint32_t group) {
    const std::int32_t smaller =
        static_cast<std::int32_t>(static_cast<std::uint32_t>(group_size[player]) - kGroupSizeStep);
    if (smaller >= kSmallestGroupSize) {
        group_size[player] = smaller;
    }
    const auto last = static_cast<std::uint32_t>(highest_group[player]);
    if (group == last) {
        return;
    }
    const std::uint32_t from = player * kUnitGroups + last;
    const std::uint32_t to = player * kUnitGroups + group;
    AiAgentData& census = g_aiCensus.get();
    std::uint32_t* attackDelays = &g_aiArmyState.get().attack_delays[0][0];
    std::uint16_t* targetBuildings = &census.group_target_buildings[0][0];
    targetBuildings[to] = targetBuildings[from];
    attackDelays[from] = 0;
    targetBuildings[from] = 0;
    attackDelays[to] = 0;
    AiGroupTarget* targets = &group_targets[0][0];
    targets[to].patrol0 = targets[from].patrol0;
    targets[to].patrol1 = targets[from].patrol1;
    targets[to].prey = targets[from].prey;
    targets[from].patrol0 = 0;
    targets[from].patrol1 = 0;
    targets[from].prey = 0;
    std::uint8_t* defending = &census.group_defending[0][0];
    defending[to] = defending[from];
    defending[from] = 0;
    std::uint8_t* stealFlags = &group_flags[0][0];
    stealFlags[to] = stealFlags[from];
    stealFlags[from] = 0;
    // The whole list, then the length.
    for (std::uint32_t k = 0; k < kGroupSlots; ++k) {
        ListMembers(g_aiMapWorld, to)[k] = ListMembers(g_aiMapWorld, from)[k];
    }
    ListLength(g_aiMapWorld, to) = ListLength(g_aiMapWorld, from);
    ListLength(g_aiMapWorld, from) = 0;
    highest_group[player] -= 1;
}

// 0x5926e0: Puts a computer player's new mage into the unit group (1..97 members) with the fewest mages, so that every
// group gets magic support. Returns whether it was put into one.
std::uint32_t ai::AiGroupOrders::AssignMage(std::uint32_t player, std::uint32_t mage) {
    std::uint32_t* bits = settlers_with_orders;
    const std::uint32_t mask = OrderMask(mage);
    if (OrderWord(bits, mage) & mask) {
        return mask & 0xffffff00u;  // AL = 0 (EAX: the mask's upper bytes)
    }
    CGameData* world = g_aiMapWorld;
    const std::uint32_t base = player * kUnitGroups;
    const std::int32_t* mages = &group_mages[0][0] + base;
    std::int32_t fewest = kMageLimit;
    std::uint32_t chosen = 0;
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        const auto length = static_cast<std::uint32_t>(ListLength(world, base + group));
        if (length != 0 && length < kMageGroupLength && mages[group] < fewest) {
            fewest = mages[group];
            chosen = group;
        }
    }
    if (chosen == 0) {
        return player & 0xffffff00u;  // AL = 0 (EAX: the player's upper bytes)
    }
    const std::uint32_t index = base + chosen;
    ListMembers(g_aiMapWorld, index)[ListLength(g_aiMapWorld, index)] = static_cast<std::uint16_t>(mage);
    ListLength(g_aiMapWorld, index) += 1;
    (&group_mages[0][0])[index] += 1;
    std::uint32_t& word = OrderWord(bits, mage);
    word |= mask;
    return (word & 0xffffff00u) | 1;  // AL = 1 on the bitset dword's upper bytes
}

// 0x592820: Puts a computer player's new soldier into the first unit group with room (growing the groups when all are
// full); a new group's gather point is set next to the player's nearest building. Returns whether it was put into one.
std::uint32_t ai::AiGroupOrders::AssignSoldier(std::uint32_t player, std::uint32_t soldier) {
    std::uint32_t* bits = settlers_with_orders;
    const std::uint32_t mask = OrderMask(soldier);
    const std::uint32_t wordOffset = (soldier >> 5) * 4;
    if (OrderWord(bits, soldier) & mask) {
        return wordOffset & 0xffffff00u;  // AL = 0 on the dword offset's upper bytes
    }
    CGameData* world = g_aiMapWorld;
    std::int32_t& size = group_size[player];
    const std::uint32_t base = player * kUnitGroups;
    // The first group below the size; when all are full the size grows and the search starts again at group 1.
    std::uint32_t group = kFirstGroup;
    while (static_cast<std::uint32_t>(ListLength(world, base + group)) >= static_cast<std::uint32_t>(size)) {
        if (group < kLastGroup) {
            ++group;
            continue;
        }
        const std::int32_t grown = static_cast<std::int32_t>(static_cast<std::uint32_t>(size) + kGroupSizeStep);
        group = kFirstGroup;
        size = grown;
        if (grown > kLargestGroupSize) {
            size = kLargestGroupSize;
            return static_cast<std::uint32_t>(grown) & 0xffffff00u;  // AL = 0
        }
    }
    const std::uint32_t index = base + group;
    ListMembers(world, index)[ListLength(world, index)] = static_cast<std::uint16_t>(soldier);
    world = g_aiMapWorld;
    if (ListLength(world, index) == 0) {
        // The group's first member: gather near the nearest building of the player.
        std::int32_t nearestArea = kNoArea;
        std::int32_t nearest = kFarthest;
        std::uint16_t buildingX = 0;
        std::uint16_t buildingY = 0;
        for (std::uint32_t area = 1; area < world->area_high_water + 1; ++area) {
            if ((&world->areas[0])[area].player != player) {
                continue;
            }
            std::int32_t building = AI_FirstMilitaryBuildingInArea(player, area);
            if (building < 1) {
                building = AI_FirstBuildingInArea(player, area);
            }
            world = g_aiMapWorld;
            if (building < 1) {
                continue;
            }
            const layout::Building& record = world->buildings[building];
            const layout::Settler& settler = (&world->settlers[0])[soldier];
            const std::int32_t distance = TileDistance(settler.x, settler.y, record.x, record.y);
            world = g_aiMapWorld;
            if (distance < nearest) {
                nearest = distance;
                nearestArea = static_cast<std::int32_t>(area);
                buildingX = world->buildings[building].x;
                buildingY = world->buildings[building].y;
            }
        }
        AiGroupPosition& gather = (&gather_positions[0][0])[index];
        const AiGroupPosition& offset = gather_offsets[group];
        if (nearestArea >= 1) {
            gather.x = static_cast<std::int16_t>(offset.x + buildingX);
            gather.y = static_cast<std::int16_t>(offset.y + buildingY);
            (&home_areas[0][0])[index] = static_cast<std::uint16_t>(nearestArea);
        } else {
            const layout::Settler& settler = (&world->settlers[0])[soldier];
            gather.x = static_cast<std::int16_t>(offset.x + settler.x);
            gather.y = static_cast<std::int16_t>(offset.y + settler.y);
        }
    }
    world = g_aiMapWorld;
    ListLength(world, index) += 1;
    if (static_cast<std::int32_t>(group) > highest_group[player]) {
        highest_group[player] = static_cast<std::int32_t>(group);
    }
    OrderWord(bits, soldier) |= mask;
    return (wordOffset & 0xffffff00u) | 1;  // AL = 1 on the dword offset's upper bytes
}

// 0x592bf0: Dissolves the computer players' unit groups that are too small (at most a quarter of the group size,
// without a target) or have no melee soldiers left, so their members can be regrouped.
void ai::AiGroupOrders::DisbandWeakGroups() {
    for (std::uint32_t player = 0; player < kPlayers; ++player) {
        if (g_aiMapWorld.get()->players[player].active != kComputerControlled) {
            continue;
        }
        for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
            const std::uint32_t index = player * kUnitGroups + group;
            const auto length = static_cast<std::uint32_t>(ListLength(g_aiMapWorld, index));
            const std::int32_t quarter = group_size[player] / 4;
            if (length <= static_cast<std::uint32_t>(quarter) && length != 0 && TargetBuilding(index) == 0) {
                DisbandGroup(player, group);
            }
            CGameData* world = g_aiMapWorld;
            const auto members = static_cast<std::uint32_t>(ListLength(world, index));
            if (members == 0) {
                continue;
            }
            bool melee = false;
            for (std::uint32_t k = 0; k < members && !melee; ++k) {
                melee = IsMeleeSoldier(world->settlers[ListMembers(world, index)[k]].art);
            }
            if (!melee) {
                DisbandGroup(player, group);
            }
        }
    }
}

// 0x592620: Sends a computer player's unit group back to its gather point (unless enemy bowmen are close to it).
void ai::AiGroupOrders::ReturnGroupHome(std::uint32_t player, std::uint32_t group) {
    CGameData* world = g_aiMapWorld;
    const std::uint32_t index = player * kUnitGroups + group;
    if (static_cast<std::uint32_t>(ListLength(world, index)) <= 1) {
        return;  // a leftover of the index arithmetic
    }
    const layout::Settler& first = world->settlers[ListMembers(world, index)[0]];
    const std::int32_t bowmen =
        AI_CountEnemyBowmenOnTerritoryNear(&g_aiEnemySearch.get(), first.x, first.y, kBowmenDistance, player);
    if (bowmen != 0) {
        return;
    }
    char text[kCenterTextBytes];
    msvc6::Sprintf(text, texts::kAiCenterGroup.c_str(), player, group);
    TellDebugger(text);
    const AiGroupPosition& gather = (&gather_positions[0][0])[index];
    g_aiCommandSender->SendMoveGroup(player, group, gather.x, gather.y);
}

// 0x5923e0: Picks a computer player's spare unit group for an attack: the one nearest to the target building, or
// (without a building) the first one ready to go; -1 if there is none. Original quirk, kept: the distance is measured
// to the point (building x, building x).
std::int32_t ai::AiGroupOrders::FindSpareGroup(std::uint32_t player, std::uint32_t building, std::uint8_t anyDelay) {
    bool spare[kUnitGroups];
    FindSpareGroups(this, g_aiMapWorld, player, spare);
    const std::uint32_t* delays = &g_aiArmyState.get().attack_delays[0][0];
    const std::int32_t base = static_cast<std::int32_t>(player * kUnitGroups);
    std::int32_t nearest = kFarthest;
    std::int32_t result = -1;
    for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
        const std::uint32_t index = player * kUnitGroups + group;
        CGameData* world = g_aiMapWorld;
        if (!spare[group] || TargetBuilding(index) != 0 || ListLength(world, index) < group_size[player] / 2) {
            continue;
        }
        if (building == 0 && delays[index] == 0) {
            return static_cast<std::int32_t>(group);
        }
        const layout::Settler& first = world->settlers[ListMembers(world, index)[0]];
        const std::uint16_t bx = (&world->buildings[0])[building].x;
        // original quirk: the building's x twice
        const std::int32_t distance = TileDistance(bx, bx, first.x, first.y);
        if (distance < nearest) {
            nearest = distance;
            result = static_cast<std::int32_t>(group);
        }
    }
    if (delays[base + result] != 0 && anyDelay == 0) {  // (index base - 1 for -1, reproduced)
        result = -1;
    }
    return result;
}

// 0x591c40: Rebuilds the bitset of settlers that have military orders from the computer players' unit groups and
// hunters (and recounts the mages per group), every so often.
void ai::AiGroupOrders::RebuildAssignedSettlers() {
    for (std::uint32_t& bits : settlers_with_orders) {
        bits = 0;
    }
    for (std::uint32_t player = 0; player < kPlayers; ++player) {
        if (g_aiMapWorld.get()->players[player].active != kComputerControlled) {
            continue;
        }
        for (std::uint32_t group = kFirstGroup; group <= kLastGroup; ++group) {
            const std::uint32_t index = player * kUnitGroups + group;
            std::int32_t& mages = (&group_mages[0][0])[index];
            mages = 0;
            for (std::uint32_t k = 0; k < static_cast<std::uint32_t>(ListLength(g_aiMapWorld, index)); ++k) {
                const std::uint32_t member = ListMembers(g_aiMapWorld, index)[k];
                OrderWord(settlers_with_orders, member) |= OrderMask(member);
                if (Value(g_aiMapWorld.get()->settlers[ListMembers(g_aiMapWorld, index)[k]].art) ==
                    Value(SettlerType::Mage)) {
                    ++mages;
                }
            }
        }
        for (const HunterEntry& entry : g_aiHunterVectors[player]) {
            OrderWord(settlers_with_orders, entry.hunter) |= OrderMask(entry.hunter);
        }
    }
}

// 0x593cd0: Puts all of a computer player's soldiers and mages that are not in a unit group yet into one, every so
// often.
void ai::AiGroupOrders::AssignIdleUnits(std::uint32_t player) {
    // The order of the chains counts.
    constexpr SettlerType kSoldierTypes[] = {
        SettlerType::Swordsman1, SettlerType::Swordsman2, SettlerType::Swordsman3,
        SettlerType::Bowman1,    SettlerType::Bowman2,    SettlerType::Bowman3,
        SettlerType::Pikeman1,   SettlerType::Pikeman2,   SettlerType::Pikeman3,
    };
    const layout::Player& record = g_aiMapWorld.get()->players[player];
    std::uint32_t soldiers[std::size(kSoldierTypes)];
    for (std::size_t k = 0; k < std::size(kSoldierTypes); ++k) {
        soldiers[k] = record.settler_lists[Value(kSoldierTypes[k])];
    }
    std::uint32_t mage = record.settler_lists[Value(SettlerType::Mage)];
    bool any = false;
    do {
        any = false;
        for (std::uint32_t& soldier : soldiers) {
            if (soldier != 0) {
                AssignSoldier(player, soldier);
                soldier = g_aiMapWorld.get()->settlers[soldier].next;
                any = true;
            }
        }
        if (mage != 0) {
            AssignMage(player, mage);
            mage = g_aiMapWorld.get()->settlers[mage].next;
            any = true;
        }
    } while (any);
}

}  // namespace s3re::game

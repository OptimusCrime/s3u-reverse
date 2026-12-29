// Computer-player helpers around building sites, military buildings and
// the CompMapWorkerAgent globals (computer players A2, batch 3;
// re/computer_players.md).
//
//   0x00571d00 AI_HasSiteNoteInArea(type, area) fastcall (const u16*,
//              const u16*): scans the current computer player's 300 notes
//              (g_aiPlayer): 1 if a type-4 note (probably
//              T_DO_BUILD_HOUSE_NOTE) is for that building type, or a
//              type-2 note (probably HOUSE_GROUND_REQUEST_NOTE) for another
//              type, and its position (+0x1e / +0x20) lies in that area
//              (AI_AreaAlongRow); else 0.
//   0x00571d90 AI_HasBuildingNear(type, x, y, distance, player) fastcall
//              (CX, DX, three stack dwords, ret 0xc): 1 if one of the
//              player's buildings of that type (any buildup) is at most
//              `distance` steps (TileDistance) from (x, y); else 0.
//   0x00571e30 AI_CountBuildingsNear(type, x, y, distance, player): the
//              same, counting (type 0xffff: any type). AX = the count.
//   0x00571ee0 AI_NextGarrisonedMilitaryBuilding(start, player) fastcall
//              (CX, DL): round robin from start + 1 over the building ids
//              (AI_BuildingIfUsed_58e1c0) for the player's small tower,
//              large tower or castle with a garrison (+8 != 0). AX = its
//              id, or 0xffff after a full round; EAX's upper half is that
//              of the last lookup's result (reproduced).
//   0x005720c0 AI_CheckBasicEconomy(player, data) thiscall-like (ECX =
//              const u16* player, the node data on the stack, ret 4):
//              AiArea::basic_economy = 1 if the node has a sawmill, a
//              woodcutter and a small tower and the race's basics (Roman
//              and Amazon: stonecutter and forester; Egyptian: stonecutter;
//              Asian: forester), else 0 (also for a race above 3). EAX = it.
//   0x00572420 AI_CountNodeBuildingsByType(const u16* player, const u16*
//              area) fastcall: the player's AiAreaNode of that area
//              (CEvaLand list g_aiLandEvaluation->lists[player], node word
//              +8); none: EAX = the list head. Otherwise its building_counts
//              are cleared and refilled: per building id (AI_GetBuilding,
//              until it reports the end) of that player whose door tile
//              lies in the area (AI_BuildingArea) +1 for its type. *player
//              and *area are re-read per building. EAX = GetBuilding's end
//              flag. Callers CEvaLand::ProcessPendingEvents 0x554980,
//              CEvaLand::AddArea 0x555260.
//   0x005930f0 AI_ResetUnitGroup(player, group) stdcall: clears the
//              group's entries of the census g_aiCensus (defending flag,
//              target building), g_aiArmyState (attack delay) and
//              g_aiGroupOrders (target, steal flag); index player * 10 +
//              group, not range-checked.
//   0x00593f50 AI_ArmyState_Reset() thiscall (on g_aiArmyState): the
//              per-player arrays (25 * player, zeros, 2000000), group
//              attack delays 1..9 = 10 + 2 * group, the scalars (300, 500,
//              2000000) and g_aiCatapultHuntSteps = 0. EAX = this.

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/races.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kPlayers;

// Our replacements called here (S3RE_CALL, game/call.h).
s3re::game::layout::Building* __fastcall AI_BuildingIfUsed_58e1c0(std::uint32_t id);  // ai/ai_small_helpers.cpp
std::uint32_t __fastcall AI_BuildingArea(const std::uint16_t* building);  // ai/ai_helpers.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kBuildingIfUsed = 0x0058e1c0;   // AI_BuildingIfUsed_58e1c0
constexpr std::uintptr_t kBuildingArea = 0x00599610;   // AI_BuildingArea
constexpr std::uintptr_t kTileDistance = 0x004ff320;     // TileDistance (ECX = world, unused)

constexpr std::uint16_t kNone = 0xffff;
constexpr std::uint16_t kAnyType = 0xffff;

// Note types of 0x571d00 (BlackBoardNote::type).
constexpr std::uint16_t kGroundRequestNote = 2;  // probably HOUSE_GROUND_REQUEST_NOTE
constexpr std::uint16_t kBuildHouseNote = 4;     // probably T_DO_BUILD_HOUSE_NOTE

// The notes 0x571d00 reads are RequestNotes (building type, x, y; ai_layout.h).

// AI_ArmyState_Reset's values.
constexpr std::uint32_t kPlayerStep000 = 25;
constexpr std::uint32_t kFar = 2000000;
constexpr std::uint32_t kUnk504 = 300;
constexpr std::uint32_t kUnk50c = 500;

std::uint32_t Distance(std::uint32_t x1, std::uint32_t y1, std::uint32_t x2, std::uint32_t y2) {
    using Fn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t, std::uint32_t, std::uint32_t,
                                          std::uint32_t);
    return S3RE_CALL(kTileDistance, TileDistance)(x1, y1, x2, y2);
}

bool IsMilitary(BuildingType type) {
    return type == BuildingType::SmallTower || type == BuildingType::LargeTower ||
           type == BuildingType::Castle;
}

}  // namespace

using NearFn = std::uint32_t(__fastcall*)(std::uint32_t type, std::uint32_t x, std::uint32_t y,
                                          std::uint32_t distance, std::uint32_t player);
using ResetGroupFn = std::uint32_t(__stdcall*)(std::uint32_t player, std::uint32_t group);

std::uint32_t __fastcall AI_HasSiteNoteInArea(const std::uint16_t* type, const std::uint16_t* area);
std::uint32_t __fastcall AI_HasBuildingNear(std::uint32_t type, std::uint32_t x, std::uint32_t y,
                                            std::uint32_t distance, std::uint32_t player);
std::uint32_t __fastcall AI_CountBuildingsNear(std::uint32_t type, std::uint32_t x, std::uint32_t y,
                                               std::uint32_t distance, std::uint32_t player);
std::uint16_t __fastcall AI_NextGarrisonedMilitaryBuilding(std::uint32_t start, std::uint32_t player);
std::uint32_t __fastcall AI_CheckBasicEconomy(const std::uint16_t* player, void* edx, AiAreaNode* data);
void __fastcall AI_CountNodeBuildingsByType(const std::uint16_t* player, const std::uint16_t* area);
std::uint32_t __stdcall AI_ResetUnitGroup(std::uint32_t player, std::uint32_t group);
s3re::game::ai::AiArmyState* __fastcall AI_ArmyState_Reset(AiArmyState* self, void* edx);

using HasNoteFn = decltype(&AI_HasSiteNoteInArea);
S3RE_HOOK(0x00571d00, AI_HasSiteNoteInArea, HasNoteFn, Original_AI_HasSiteNoteInArea, AI_HasSiteNoteInArea);
S3RE_HOOK(0x00571d90, AI_HasBuildingNear, decltype(&AI_HasBuildingNear), Original_AI_HasBuildingNear, AI_HasBuildingNear);
S3RE_HOOK(0x00571e30, AI_CountBuildingsNear, decltype(&AI_CountBuildingsNear), Original_AI_CountBuildingsNear, AI_CountBuildingsNear);
using NextMilitaryFn = decltype(&AI_NextGarrisonedMilitaryBuilding);
S3RE_HOOK(0x00571ee0, AI_NextGarrisonedMilitaryBuilding, NextMilitaryFn, Original_AI_NextGarrisonedMilitaryBuilding,
          AI_NextGarrisonedMilitaryBuilding);
using BasicEconomyFn = decltype(&AI_CheckBasicEconomy);
S3RE_HOOK(0x005720c0, AI_CheckBasicEconomy, BasicEconomyFn, Original_AI_CheckBasicEconomy, AI_CheckBasicEconomy);
using CountNodeBuildingsFn = decltype(&AI_CountNodeBuildingsByType);
S3RE_HOOK(0x00572420, AI_CountNodeBuildingsByType, CountNodeBuildingsFn, Original_AI_CountNodeBuildingsByType,
          AI_CountNodeBuildingsByType);
S3RE_HOOK(0x005930f0, AI_ResetUnitGroup,decltype(&AI_ResetUnitGroup), Original_AI_ResetUnitGroup, AI_ResetUnitGroup);
using ArmyResetFn = decltype(&AI_ArmyState_Reset);
S3RE_HOOK(0x00593f50, AI_ArmyState_Reset, ArmyResetFn, Original_AI_ArmyState_Reset, AI_ArmyState_Reset);

// Purpose: Whether the computer player already has a building order for
// this type (or a ground request for another type) in an economy area,
// probably so that it doesn't plan the same site twice.
std::uint32_t __fastcall AI_HasSiteNoteInArea(const std::uint16_t* type, const std::uint16_t* area) {
    for (std::size_t id = 0; id < kMaxNotes; ++id) {
        const auto* note = static_cast<const RequestNote*>(g_aiPlayer.get()->notes[id]);
        if (note == nullptr) {
            continue;
        }
        const bool sameType = note->building_type == *type;
        const bool candidate =
            (note->type == kBuildHouseNote && sameType) || (note->type == kGroundRequestNote && !sameType);
        if (candidate &&
            static_cast<std::uint16_t>(ai::AreaAlongRow(note->x, note->y)) == *area) {
            return 1;
        }
    }
    return 0;
}

// Purpose: Whether the player has a building of a type within a distance
// of a position (e.g. a tower near a planned site).
std::uint32_t __fastcall AI_HasBuildingNear(std::uint32_t type, std::uint32_t x, std::uint32_t y,
                                            std::uint32_t distance, std::uint32_t player) {
    std::uint32_t error = 0;
    std::uint32_t id = 0;
    for (;;) {
        ++id;
        const auto* building = ai::BuildingOf(id, &error);
        if (building != nullptr && building->owner == static_cast<std::uint8_t>(player) &&
            static_cast<std::uint16_t>(type) == Value(building->art) &&
            Distance(x & 0xffff, y & 0xffff, building->x, building->y) <= (distance & 0xffff)) {
            return 1;
        }
        if (error != 0) {
            return 0;
        }
    }
}

// Purpose: How many of the player's buildings of a type (0xffff: of any
// type) lie within a distance of a position.
std::uint32_t __fastcall AI_CountBuildingsNear(std::uint32_t type, std::uint32_t x, std::uint32_t y,
                                               std::uint32_t distance, std::uint32_t player) {
    std::uint32_t error = 0;
    std::uint32_t count = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        const auto* building = ai::BuildingOf(id, &error);
        if (building != nullptr && building->owner == static_cast<std::uint8_t>(player)) {
            const auto wanted = static_cast<std::uint16_t>(type);
            if ((wanted == Value(building->art) || wanted == kAnyType) &&
                Distance(x & 0xffff, y & 0xffff, building->x, building->y) <= (distance & 0xffff)) {
                ++count;
            }
        }
    } while (error == 0);
    return (error & 0xffff0000u) | (count & 0xffff);
}

// Purpose: The player's next military building with soldiers inside,
// going round the building ids (probably to pick the next one to take
// soldiers from or to check).
std::uint16_t __fastcall AI_NextGarrisonedMilitaryBuilding(std::uint32_t startArg, std::uint32_t playerArg) {
    using LookupFn = std::uint32_t(__fastcall*)(std::uint32_t id);
    const auto player = static_cast<std::uint8_t>(playerArg);
    const auto last = static_cast<std::uint16_t>(g_aiWorld.get()->building_high_water);
    // 0x571ef4..0x571f06: the id after `start`, or 0.
    auto start = static_cast<std::uint16_t>(startArg);
    if (start > last || start == kNone) {
        start = 0;
    } else {
        ++start;
        if (start >= last) {
            start = 0;
        }
    }
    // (AX: both callers, 0x56cd46 and 0x57e3ce, read the low word only)
    std::uint16_t id = start;
    for (;;) {
        const layout::Building* building = S3RE_CALL(kBuildingIfUsed, AI_BuildingIfUsed_58e1c0)(id);
        if (building != nullptr && building->owner == player && building->garrison != 0 &&
            IsMilitary(building->art)) {
            return id;
        }
        ++id;
        if (static_cast<std::int32_t>(id) >= static_cast<std::int32_t>(last) + 1) {
            id = 0;
        }
        if (id == start) {
            return kNone;
        }
    }
}

// Purpose: Whether a computer player's node has its basic economy (a
// sawmill, woodcutters, a small tower and the race's stone and forestry
// buildings), stored in the node.
std::uint32_t __fastcall AI_CheckBasicEconomy(const std::uint16_t* player, void* /*edx*/, AiAreaNode* data) {
    const auto& counts = data->value.building_counts;
    // The race is compared as a word (0x5720d0).
    const auto race = static_cast<std::uint16_t>(g_aiWorld.get()->players[*player].race);
    const bool sawmill = counts[Value(BuildingType::Sawmill)] != 0;
    const bool stone = counts[Value(BuildingType::Stonecutter)] != 0;
    const bool wood = counts[Value(BuildingType::Woodcutter)] != 0;
    const bool forester = counts[Value(BuildingType::Forester)] != 0;
    const bool tower = counts[Value(BuildingType::SmallTower)] != 0;
    bool ready = false;
    if (sawmill) {
        switch (race) {
        case Value(Race::Roman):
        case Value(Race::Amazon): ready = stone && wood && forester && tower; break;
        case Value(Race::Egyptian): ready = stone && wood && tower; break;
        case Value(Race::Asian): ready = wood && forester && tower; break;
        default: break;
        }
    }
    data->value.basic_economy = ready ? 1 : 0;
    return data->value.basic_economy;
}

// Purpose: Recounts the player's buildings per type in one of its economy
// areas (the T_ECONOMY_AGENT's build decisions read these counts), when
// the land evaluation adds or updates the area.
void __fastcall AI_CountNodeBuildingsByType(const std::uint16_t* player, const std::uint16_t* area) {
    const auto* land = g_aiLandEvaluation.get();
    const AiAreaNode* head = land->lists[*player].head;
    AiAreaNode* node = nullptr;
    for (AiAreaNode* at = head->next; at != head; at = at->next) {
        if (at->value.area == *area) {
            node = at;
            break;
        }
    }
    if (node == nullptr) {
        return;
    }
    for (std::uint16_t& count : node->value.building_counts) {
        count = 0;
    }
    std::uint32_t error = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        const auto* building = ai::BuildingOf(id, &error);
        if (building != nullptr && *player == building->owner &&
            *area == static_cast<std::uint16_t>(
                         S3RE_CALL(kBuildingArea, AI_BuildingArea)(ai::LowWord(id)))) {
            ++(&node->value.building_counts[0])[Value(building->art)];  // not range-checked, as in the original
        }
    } while (error == 0);
}

// Purpose: Forgets what the computer players planned for one of a player's
// unit groups (probably when the group is disbanded or re-formed).
std::uint32_t __stdcall AI_ResetUnitGroup(std::uint32_t player, std::uint32_t group) {
    // Flat index, not range-checked (like the original's address arithmetic).
    const std::uint32_t index = player * kUnitGroups + group;
    AiAgentData& census = g_aiCensus;
    AiArmyState& army = g_aiArmyState;
    AiGroupOrders& orders = g_aiGroupOrders;
    (&census.group_defending[0][0])[index] = 0;
    (&census.group_target_buildings[0][0])[index] = 0;
    (&army.attack_delays[0][0])[index] = 0;
    AiGroupTarget& target = (&orders.group_targets[0][0])[index];
    target.patrol0 = 0;
    target.patrol1 = 0;
    target.prey = 0;
    (&orders.group_flags[0][0])[index] = 0;
    return index;
}

// Purpose: Resets the computer players' shared army state (at game start
// and when the AI state is loaded).
s3re::game::ai::AiArmyState* __fastcall AI_ArmyState_Reset(AiArmyState* self, void* /*edx*/) {
    for (std::size_t p = 0; p < kPlayers; ++p) {
        self->military_steps[p] = kPlayerStep000 * static_cast<std::uint32_t>(p);
        self->spell_steps[p] = 0;
        self->gather_countdowns[p] = 0;
        self->thief_hunt_steps[p] = 0;
        self->mage_hunt_steps[p] = 0;
        g_aiCatapultHuntSteps[p] = 0;
        self->geologist_timers[p] = kFar;
        // Groups 1..9 (the original's row pointer starts at +0x198).
        for (std::uint32_t group = 1; group < kUnitGroups; ++group) {
            self->attack_delays[p][group] = 10 + 2 * group;
        }
    }
    self->start_attack_calls = 0;
    self->disband_steps = kUnk504;
    self->recruit_steps = kUnk50c;
    for (std::uint32_t* value : {&self->settler_census_steps, &self->building_census_steps, &self->unk518}) {
        *value = kFar;
    }
    self->rebuild_steps = 0;
    return self;
}

}  // namespace s3re::game

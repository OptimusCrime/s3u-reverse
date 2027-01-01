// Computer-player helpers around building sites, military buildings and the military AI's groups
// (re/computer_players.md).

#include "game/ai/ai_helpers.h"
#include "game/ai/ai_site_queries.h"
#include "game/ai/ai_small_helpers.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/races.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kPlayers;

namespace {

constexpr std::uint16_t kNone = 0xffff;
constexpr std::uint16_t kAnyType = 0xffff;

// Note types of AI::HasSiteNoteInArea (BlackBoardNote::type).
constexpr std::uint16_t kGroundRequestNote = 2;  // probably HOUSE_GROUND_REQUEST_NOTE
constexpr std::uint16_t kBuildHouseNote = 4;     // probably T_DO_BUILD_HOUSE_NOTE

// The notes AI::HasSiteNoteInArea reads are RequestNotes (building type, x, y; ai_layout.h).

// AI_ArmyState_Reset's values.
constexpr std::uint32_t kPlayerStep000 = 25;
constexpr std::uint32_t kFar = 2000000;
constexpr std::uint32_t kUnk504 = 300;
constexpr std::uint32_t kUnk50c = 500;

std::uint32_t Distance(std::uint32_t x1, std::uint32_t y1, std::uint32_t x2, std::uint32_t y2) {
    return TileDistance(x1, y1, x2, y2);
}

bool IsMilitary(BuildingType type) {
    return type == BuildingType::SmallTower || type == BuildingType::LargeTower || type == BuildingType::Castle;
}

}  // namespace

std::uint32_t AI_HasSiteNoteInArea(const std::uint16_t* type, const std::uint16_t* area);
std::uint32_t AI_HasBuildingNear(std::uint32_t type, std::uint32_t x, std::uint32_t y, std::uint32_t distance,
                                 std::uint32_t player);
std::uint32_t AI_CountBuildingsNear(std::uint32_t type, std::uint32_t x, std::uint32_t y, std::uint32_t distance,
                                    std::uint32_t player);
std::uint16_t AI_NextGarrisonedMilitaryBuilding(std::uint32_t start, std::uint32_t player);
std::uint32_t AI_CheckBasicEconomy(const std::uint16_t* player, AiArea* data);
void AI_CountNodeBuildingsByType(const std::uint16_t* player, const std::uint16_t* area);
std::uint32_t AI_ResetUnitGroup(std::uint32_t player, std::uint32_t group);
s3re::game::ai::AiArmyState* AI_ArmyState_Reset(AiArmyState* self);

S3RE_FUNCTION(0x00571d00, AI_HasSiteNoteInArea);
S3RE_FUNCTION(0x00571d90, AI_HasBuildingNear);
S3RE_FUNCTION(0x00571e30, AI_CountBuildingsNear);
S3RE_FUNCTION(0x00571ee0, AI_NextGarrisonedMilitaryBuilding);
S3RE_FUNCTION(0x005720c0, AI_CheckBasicEconomy);
S3RE_FUNCTION(0x00572420, AI_CountNodeBuildingsByType);
S3RE_FUNCTION(0x005930f0, AI_ResetUnitGroup);
S3RE_FUNCTION(0x00593f50, AI_ArmyState_Reset);

// 0x571d00: Whether the computer player already has a building order for this type (or a ground request for another
// type) in an economy area, probably so that it doesn't plan the same site twice.
std::uint32_t AI_HasSiteNoteInArea(const std::uint16_t* type, const std::uint16_t* area) {
    for (std::size_t id = 0; id < kMaxNotes; ++id) {
        const auto* note = static_cast<const RequestNote*>(g_aiPlayer.get()->notes[id].get());
        if (note == nullptr) {
            continue;
        }
        const bool sameType = note->building_type == *type;
        const bool candidate =
            (note->type == kBuildHouseNote && sameType) || (note->type == kGroundRequestNote && !sameType);
        if (candidate && static_cast<std::uint16_t>(ai::AreaAlongRow(note->x, note->y)) == *area) {
            return 1;
        }
    }
    return 0;
}

// 0x571d90: Whether the player has a building of a type within a distance of a position (e.g. a tower near a planned
// site).
std::uint32_t AI_HasBuildingNear(std::uint32_t type, std::uint32_t x, std::uint32_t y, std::uint32_t distance,
                                 std::uint32_t player) {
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

// 0x571e30: How many of the player's buildings of a type (0xffff: of any type) lie within a distance of a position.
std::uint32_t AI_CountBuildingsNear(std::uint32_t type, std::uint32_t x, std::uint32_t y, std::uint32_t distance,
                                    std::uint32_t player) {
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

// 0x571ee0: The player's next military building with soldiers inside, going round the building ids from start + 1
// (probably to pick the next one to take soldiers from or to check); 0xffff after a full round.
std::uint16_t AI_NextGarrisonedMilitaryBuilding(std::uint32_t startArg, std::uint32_t playerArg) {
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
    std::uint16_t id = start;
    for (;;) {
        const layout::Building* building = AI_BuildingIfUsed_58e1c0(id);
        if (building != nullptr && building->owner == player && building->garrison != 0 && IsMilitary(building->art)) {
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

// 0x5720c0: Whether a computer player's node has its basic economy (a sawmill, woodcutters, a small tower and the
// race's stone and forestry buildings), stored in the node.
std::uint32_t AI_CheckBasicEconomy(const std::uint16_t* player, AiArea* data) {
    const auto& counts = data->building_counts;
    // The race is compared as a word.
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
    data->basic_economy = ready ? 1 : 0;
    return data->basic_economy;
}

// 0x572420: Recounts the player's buildings per type in one of its economy areas (the economy agent's build decisions
// read these counts), when the land evaluation adds or updates the area.
void AI_CountNodeBuildingsByType(const std::uint16_t* player, const std::uint16_t* area) {
    AiArea* record = g_aiLandEvaluation->FindArea(*player, *area);
    if (record == nullptr) {
        return;
    }
    for (std::uint16_t& count : record->building_counts) {
        count = 0;
    }
    std::uint32_t error = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        const auto* building = ai::BuildingOf(id, &error);
        if (building != nullptr && *player == building->owner &&
            *area == static_cast<std::uint16_t>(AI_BuildingArea(ai::LowWord(id)))) {
            ++(&record->building_counts[0])[Value(building->art)];  // not range-checked
        }
    } while (error == 0);
}

// 0x5930f0: Forgets what the computer players planned for one of a player's unit groups (probably when the group is
// disbanded or re-formed).
std::uint32_t AI_ResetUnitGroup(std::uint32_t player, std::uint32_t group) {
    // Flat index, not range-checked.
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

// 0x593f50: Resets the computer players' shared army state (at game start and when the AI state is loaded).
s3re::game::ai::AiArmyState* AI_ArmyState_Reset(AiArmyState* self) {
    for (std::size_t p = 0; p < kPlayers; ++p) {
        self->military_steps[p] = kPlayerStep000 * static_cast<std::uint32_t>(p);
        self->spell_steps[p] = 0;
        self->gather_countdowns[p] = 0;
        self->thief_hunt_steps[p] = 0;
        self->mage_hunt_steps[p] = 0;
        g_aiCatapultHuntSteps[p] = 0;
        self->geologist_timers[p] = kFar;
        // Groups 1..9.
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

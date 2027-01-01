// The military AI's "army" object g_aiGroupOrders (Rainer\CompMapWorkerAgent.cpp; AiGroupOrders in ai_layout.h,
// re/computer_players.md "Army"): its reset, the share of a group that fights, and the hunters.

#include "game/ai/ai_army.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/job_ids.h"
#include "game/globals.h"
#include "game/layout.h"
#include "msvc6/range_errors.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

std::vector<HunterEntry> g_aiHunterVectors[20];
using layout::kPlayers;

namespace {

constexpr std::int32_t kInitialGroupSize = 7;
constexpr std::uint32_t kGroupSlots = 100;   // settlers per unit group list (CGameData::active_settlers)
constexpr std::uint32_t kOrderBits = 32000;  // the settler bitset's size
constexpr double kPercent = 100.0;

// Where each group gathers relative to the gather position: groups 1..9; group 0's entry is left as it is.
constexpr AiGroupPosition kGatherOffsets[kUnitGroups] = {
    {0, 0}, {0, 0}, {9, 18}, {-9, -18}, {-18, 0}, {18, 0}, {-9, 18}, {27, 18}, {-27, -18}, {18, -27},
};

}  // namespace

AiGroupOrders* AI_Army_Reset(AiGroupOrders* self);

S3RE_FUNCTION(0x00591e00, AI_Army_Reset);
S3RE_METHOD(0x00593040, ai::AiGroupOrders::GroupFightingShareAbove);
S3RE_METHOD(0x005934a0, ai::AiGroupOrders::PruneHunters);

// 0x591e00: Resets the computer players' military orders (unit groups, targets, gather points, hunters) at game start,
// when the AI state is loaded and when the military AI asks for a fresh start.
AiGroupOrders* AI_Army_Reset(AiGroupOrders* self) {
    for (std::uint32_t& bits : self->settlers_with_orders) {
        bits = 0;
    }
    for (std::size_t p = 0; p < kPlayers; ++p) {
        self->highest_group[p] = 0;
        g_aiHunterVectors[p].clear();
        self->gather_buildings[p] = 0;
        self->thief_cursors[p] = 0;
        for (std::size_t group = 0; group < kUnitGroups; ++group) {
            self->patrol_steps[p][group] = 0;
            self->group_targets[p][group] = AiGroupTarget{0, 0, 0};
            self->home_areas[p][group] = 0;
            self->home_buildings[p][group] = 0;
            self->group_flags[p][group] = 0;
            self->group_mages[p][group] = 0;
        }
        self->group_size[p] = kInitialGroupSize;
    }
    for (std::size_t group = 1; group < kUnitGroups; ++group) {
        self->gather_offsets[group] = kGatherOffsets[group];
    }
    return self;
}

// 0x593040: Whether more than a given share of a computer player's unit group is fighting, for the military AI's
// decision to gather or attack.
std::uint32_t ai::AiGroupOrders::GroupFightingShareAbove(std::uint32_t player, std::uint32_t group,
                                                         std::int32_t percent) {
    const CGameData* world = g_aiMapWorld;
    const std::uint32_t index = player * kUnitGroups + group;
    const auto length = static_cast<std::uint32_t>((&world->active_settler_counts[0][0])[index]);
    if (length == 0) {
        return index & 0xffffff00u;  // AL = 0 on top of the index arithmetic
    }
    const std::uint16_t* members = &world->active_settlers[0][0][0] + index * kGroupSlots;
    double fighting = 0.0;
    for (std::uint32_t i = 0; i < length; ++i) {
        if (world->settlers[members[i]].job == SettlerJob::UnitFighting) {
            fighting += 1.0;
        }
    }
    const double share = fighting / static_cast<double>(length) * kPercent;
    return static_cast<double>(percent) < share ? 1 : 0;
}

// 0x5934a0: Drops the hunters of a computer player whose prey is gone or has left the player's land, so that they can
// get new orders. Original quirk, kept: after an erased entry the one that moves into its place is skipped.
void ai::AiGroupOrders::PruneHunters(std::uint32_t player) {
    std::vector<HunterEntry>& hunters = g_aiHunterVectors[player];
    for (std::size_t k = 0; k < hunters.size(); ++k) {
        const HunterEntry entry = hunters[k];
        if (entry.target != 0) {
            const CGameData* world = g_aiMapWorld;
            const layout::Settler& prey = world->settlers[entry.target];  // (not range-checked)
            const std::uint16_t area = (&world->tiles[0][0])[prey.x * layout::kMapRowTiles + prey.y].area;
            if (world->areas[area].player == player) {
                continue;  // still on the player's land
            }
        }
        if (entry.hunter >= kOrderBits) {
            msvc6::ThrowBitsetPosition();
        }
        settlers_with_orders[entry.hunter >> 5] &= ~(1u << (entry.hunter & 31));
        // Original quirk: the walk skips the entry that moves into this place.
        hunters.erase(hunters.begin() + static_cast<std::ptrdiff_t>(k));
    }
}

}  // namespace s3re::game

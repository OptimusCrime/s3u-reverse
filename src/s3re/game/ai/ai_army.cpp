// The military AI's "army" object g_aiGroupOrders (Rainer\CompMapWorkerAgent.cpp;
// AiGroupOrders in ai_layout.h, re/computer_players.md).
//
//   0x00591e00 AI::Army::Reset() thiscall (on g_aiGroupOrders): clears the
//              settler bitset (+0xca8, 1000 dwords, from the top down);
//              per player the highest group (+0x1d10), the gather building
//              (+0x898), +0x8e8, the hunter vector (g_aiHunterVectors: end =
//              begin; the original's inlined erase(begin, end) copies
//              nothing) and per group the byte +0x1c48, the target
//              (+0x3e8), the home area (+0), +0x190, the steal flag
//              (+0x320) and the mage count (+0x988); the group size
//              (+0x1d60) becomes 7. Then the gather offsets of groups 1..9
//              (+0x20d4..+0x20f6; group 0's stays). EAX = this. Callers
//              AI::RunMilitary 0x58f990 (reset request), AI::Army::Army
//              0x591c10, AI::LoadState 0x596380.
//   0x00593040 AI::Army::GroupFightingShareAbove(player, group, percent)
//              thiscall (on g_aiGroupOrders, unused), ret 0xc: 1 if more
//              than `percent` % of the unit group's members
//              (CGameData::active_settlers of g_aiMapWorld, index player * 10
//              + group, not range-checked) are fighting (job UnitFighting,
//              142), else 0; for an empty group AL = 0 with the index's
//              upper bytes in EAX (reproduced; the caller tests AL). The
//              share is x87 code: the members counted as a float sum of
//              1.0, divided by the length (as an unsigned 64-bit integer),
//              times 100.0, compared with the integer percent. At the
//              thread's default 53-bit precision every step is an IEEE
//              double operation, so double arithmetic in the same order
//              gives the same result. Was GroupJob142ShareAbove. Caller
//              AI::RunMilitary 0x58f990 with 22 (before "Gathering").
//   0x005934a0 AI::Army::PruneHunters(player) thiscall (on g_aiGroupOrders),
//              ret 4: walks the player's {hunter, target} vector
//              (g_aiHunterVectors) and erases each entry without a target
//              or whose target settler stands on a tile whose economy area
//              belongs to another player, clearing the hunter's bit in the
//              settler bitset (+0xca8; an index >= 32000 calls the bitset's
//              _Xran 0x596570 first). Original quirk, kept: after an erase
//              the walk still advances, so the entry moved into the erased
//              slot is skipped. EAX = the vector's end.

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/job_ids.h"
#include "game/globals.h"
#include "game/layout.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Bitset_Xran_596570(const void*, void*);  // msvc6/exceptions.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

using namespace ai;
using layout::kPlayers;

namespace {

constexpr std::int32_t kInitialGroupSize = 7;
constexpr std::uint32_t kGroupSlots = 100;   // settlers per unit group list (CGameData::active_settlers)
constexpr std::uint32_t kOrderBits = 32000;  // the settler bitset's size
constexpr double kPercent = 100.0;

constexpr std::uintptr_t kBitsetXran = 0x00596570;  // std::bitset::_Xran (throws)

// Where each group gathers relative to the gather position (0x591f13..
// 0x591f9a): groups 1..9; group 0's entry is left as it is.
constexpr AiGroupPosition kGatherOffsets[kUnitGroups] = {
    {0, 0}, {0, 0}, {9, 18}, {-9, -18}, {-18, 0}, {18, 0}, {-9, 18}, {27, 18}, {-27, -18}, {18, -27},
};

}  // namespace

using PruneHuntersFn = std::uint32_t(__fastcall*)(AiGroupOrders* self, void* edx, std::uint32_t player);

AiGroupOrders* __fastcall AI_Army_Reset(AiGroupOrders* self, void* edx);
std::uint32_t __fastcall AI_Army_GroupFightingShareAbove(AiGroupOrders* self, void* edx, std::uint32_t player,
                                                         std::uint32_t group, std::int32_t percent);
void __fastcall AI_Army_PruneHunters(AiGroupOrders* self, void* edx, std::uint32_t player);

using ArmyResetFn = decltype(&AI_Army_Reset);
S3RE_HOOK(0x00591e00, AI_Army_Reset, ArmyResetFn, Original_AI_Army_Reset, AI_Army_Reset);
using FightingShareFn = decltype(&AI_Army_GroupFightingShareAbove);
S3RE_HOOK(0x00593040, AI_Army_GroupFightingShareAbove, FightingShareFn, Original_AI_Army_GroupFightingShareAbove,
          AI_Army_GroupFightingShareAbove);
S3RE_HOOK(0x005934a0, AI_Army_PruneHunters, decltype(&AI_Army_PruneHunters), Original_AI_Army_PruneHunters, AI_Army_PruneHunters);

// Purpose: Resets the computer players' military orders (unit groups,
// targets, gather points, hunters) at game start, when the AI state is
// loaded and when the military AI asks for a fresh start.
AiGroupOrders* __fastcall AI_Army_Reset(AiGroupOrders* self, void* /*edx*/) {
    for (std::uint32_t& bits : self->settlers_with_orders) {
        bits = 0;
    }
    AiHunterVector* hunters = g_aiHunterVectors;
    for (std::size_t p = 0; p < kPlayers; ++p) {
        self->highest_group[p] = 0;
        hunters[p].end = hunters[p].begin;  // the vector's clear()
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

// Purpose: Whether more than a given share of a computer player's unit
// group is fighting, for the military AI's decision to gather or attack.
std::uint32_t __fastcall AI_Army_GroupFightingShareAbove(AiGroupOrders* /*self*/, void* /*edx*/,
                                                         std::uint32_t player, std::uint32_t group,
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

// Purpose: Drops the hunters of a computer player whose prey is gone or
// has left the player's land, so that they can get new orders.
void __fastcall AI_Army_PruneHunters(AiGroupOrders* self, void* /*edx*/, std::uint32_t player) {
    AiHunterVector& hunters = g_aiHunterVectors.get()[player];
    HunterEntry* entry = hunters.begin;
    if (hunters.begin >= hunters.end) {
        return;
    }
    do {
        if (entry->target != 0) {
            const CGameData* world = g_aiMapWorld;
            const layout::Settler& prey = world->settlers[entry->target];  // (not range-checked)
            const std::uint16_t area = (&world->tiles[0][0])[prey.x * layout::kMapRowTiles + prey.y].area;
            if (world->areas[area].player == player) {
                ++entry;
                continue;  // still on the player's land
            }
        }
        const std::uint32_t hunter = entry->hunter;
        if (hunter >= kOrderBits) {
            S3RE_CALL(kBitsetXran, msvc6::Bitset_Xran_596570)(self->settlers_with_orders, nullptr);
        }
        self->settlers_with_orders[hunter >> 5] &= ~(1u << (hunter & 31));
        // The vector's erase(entry): the rest moves down one place.
        const HunterEntry* const end = hunters.end;
        for (HunterEntry* moved = entry + 1; moved != end; ++moved) {
            moved[-1] = *moved;
        }
        --hunters.end;
        ++entry;  // original quirk: skips the entry that moved into this slot
    } while (entry < hunters.end);
}

}  // namespace s3re::game

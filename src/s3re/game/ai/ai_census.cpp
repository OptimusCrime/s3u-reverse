// The computer players' census of the world and small helpers of
// Rainer\Cevaland.cpp (computer players, batch 1; re/computer_players.md).
// The census object (AiAgentData in ai_layout.h, 0x1ad8 bytes) is filled
// by 0x58f990 through the two counting functions below. They read the
// world through g_aiMapWorld (0x7e7b60).
//
// AI_Census_Construct (0x0055b6b0): () the constructor: dwords18e4 = 0,
//   then AI_ResetAgentData (0x55b770). EAX = this.
// AI_Census_CountBuildings (0x0055be00): () buildings[][] = 0,
//   buildings_counted = 0; then for each building id 1..building_high_water
//   (unsigned, the count re-read every time): owner < 20 and buildup == 0
//   (finished) -> ++buildings[owner][type], flat index owner * 57 + type
//   (types past 56 run into the next row, like the original). Then unk002 =
//   1, buildings_counted = 1. EAX = building_high_water + 1.
// AI_Census_ComputeTeamStrength (0x0055bea0): () for each player i:
//   team_strength[i] = 0; if player i takes part (Player::active != 0):
//   for each player j that is i or in i's team (Player::team equal):
//   += 8 * (soldiers[j][0..8] with [2], [5], [8] counted twice) and
//   += 16 * (small towers + large towers + 2 * castles of j). Then
//   team_strength_valid = 1. EAX = this.
// AI_StartPositionWalkRegion (0x0055b6e0): (player) stdcall, ret 4: the
//   player's start position (Player::start_x/start_y); 0 if either is off
//   the map (AI_IsOnMap); else from it to the right while x < map size - 1
//   (signed) and the tile is blocked (layout::kTileBlocked), and EAX =
//   Tile::walk_region there.
// AI_PtrVector_Size (0x0055bfc0): () thiscall on an MSVC 6 std::vector of
//   4-byte elements (+4 first, +8 last): 0 if first is null, else
//   (last - first) >> 2 (arithmetic shift).
// AI_UninitializedCopyPtrs (0x0055bff0): (first, last, dest) stdcall,
//   ret 0xc: copies dwords from [first, last) to dest, skipping the store
//   where dest is null (std::uninitialized_copy with construct); EAX = the
//   dest end.
// AI_CEvaLand_SumAllCells (0x005546c0): () AI_CEvaLand_GridSumAround(x, y) for every
//   cell of the land evaluation grid, rows (y) outside, the sizes re-read
//   after each call. EAX = the grid height.

#include "game/ai/ai_layout.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// ai_helpers.cpp
bool __fastcall AI_IsOnMap(std::int32_t v);
void __fastcall AI_CEvaLand_GridSumAround(ai::AiLandEvaluation* self, void* edx, std::uint32_t x, std::uint32_t y);
std::uint32_t __fastcall AI_ResetAgentData(s3re::game::ai::AiAgentData* self, void* edx);

using namespace ai;
using layout::kPlayers;

namespace {

// Soldier census weights (0x55bea0): every third kind (probably the
// highest level of each weapon) counts twice; soldiers weigh 8, towers 16.
constexpr std::uint32_t kSoldierWeight = 8;
constexpr std::uint32_t kTowerWeight = 16;

// An MSVC 6 std::vector (allocator byte at +0).
struct PtrVector {
    std::uint32_t allocator;
    std::int32_t first;  // +4
    std::int32_t last;   // +8
    std::int32_t end;    // +0xc
};
static_assert(offsetof(PtrVector, first) == 4);

}  // namespace

ai::AiAgentData* __fastcall AI_Census_Construct(s3re::game::ai::AiAgentData* self, void* edx);
std::uint32_t __fastcall AI_Census_CountBuildings(s3re::game::ai::AiAgentData* self, void* edx);
ai::AiAgentData* __fastcall AI_Census_ComputeTeamStrength(s3re::game::ai::AiAgentData* self, void* edx);
std::uint32_t __stdcall AI_StartPositionWalkRegion(std::uint32_t player);
std::uint32_t __fastcall AI_PtrVector_Size(PtrVector* self, void* edx);
std::uint32_t* __stdcall AI_UninitializedCopyPtrs(const std::uint32_t* first, const std::uint32_t* last,
                                                 std::uint32_t* dest);
void __fastcall AI_CEvaLand_SumAllCells(ai::AiLandEvaluation* self, void* edx);

S3RE_HOOK(0x0055b6b0, AI_Census_Construct, decltype(&AI_Census_Construct), Original_AI_Census_Construct, AI_Census_Construct);

// Purpose: Constructor of the computer players' census of the world.
ai::AiAgentData* __fastcall AI_Census_Construct(s3re::game::ai::AiAgentData* self, void* /*edx*/) {
    for (std::uint32_t& value : self->dwords18e4) {
        value = 0;
    }
    AI_ResetAgentData(self, nullptr);
    return self;
}

S3RE_HOOK(0x0055be00, AI_Census_CountBuildings, decltype(&AI_Census_CountBuildings), Original_AI_Census_CountBuildings, AI_Census_CountBuildings);

// Purpose: Counts every player's finished buildings per type, for the
// computer players' planning.
std::uint32_t __fastcall AI_Census_CountBuildings(s3re::game::ai::AiAgentData* self, void* /*edx*/) {
    AiAgentData* census = self;
    std::memset(census->buildings, 0, sizeof(census->buildings));
    census->buildings_counted = 0;
    // Flat like the original (owner * 57 + type; types are not range-checked).
    std::uint32_t* counts = &census->buildings[0][0];
    const CGameData* world = g_aiMapWorld;
    for (std::uint32_t id = 1; id < world->building_high_water + 1; ++id) {
        const layout::Building& building = world->buildings[id];
        if (building.owner < kPlayers && building.buildup == 0) {
            ++counts[building.owner * kBuildingTypeCount + Value(building.art)];
            world = g_aiMapWorld;
        }
    }
    census->unk002 = 1;
    census->buildings_counted = 1;
    return world->building_high_water + 1;
}

S3RE_HOOK(0x0055bea0, AI_Census_ComputeTeamStrength, decltype(&AI_Census_ComputeTeamStrength), Original_AI_Census_ComputeTeamStrength,
          AI_Census_ComputeTeamStrength);

// Purpose: Rates the military strength of each player's team (soldiers and
// towers of all players in it), probably for the computer players' attack
// and defence decisions.
ai::AiAgentData* __fastcall AI_Census_ComputeTeamStrength(s3re::game::ai::AiAgentData* self, void* /*edx*/) {
    AiAgentData* census = self;
    for (std::size_t i = 0; i < kPlayers; ++i) {
        census->team_strength[i] = 0;
        const CGameData* world = g_aiMapWorld;
        if (world->players[i].active == 0) {
            continue;
        }
        for (std::size_t j = 0; j < kPlayers; ++j) {
            if (world->players[i].active == 0) {
                continue;
            }
            if (i != j && world->players[j].team != world->players[i].team) {
                continue;
            }
            const std::uint32_t* s = census->soldiers[j];
            const std::uint32_t soldiers = s[0] + 2 * (s[2] + s[8] + s[5]) + s[1] + s[3] + s[7] + s[4] + s[6];
            census->team_strength[i] += soldiers * kSoldierWeight;
            const std::uint32_t* b = census->buildings[j];
            const auto type = [&b](BuildingType t) { return b[static_cast<std::size_t>(t)]; };
            const std::uint32_t towers =
                type(BuildingType::SmallTower) + 2 * type(BuildingType::Castle) + type(BuildingType::LargeTower);
            census->team_strength[i] += towers * kTowerWeight;
            world = g_aiMapWorld;
        }
    }
    census->team_strength_valid = 1;
    return self;
}

using PlayerFn = decltype(&AI_StartPositionWalkRegion);
S3RE_HOOK(0x0055b6e0, AI_StartPositionWalkRegion, PlayerFn, Original_AI_StartPositionWalkRegion,
          AI_StartPositionWalkRegion);

// Purpose: The walking region (connected land) of a player's start
// position, taking the first free tile to its right if it is blocked;
// probably to tell which players can reach each other on foot.
std::uint32_t __stdcall AI_StartPositionWalkRegion(std::uint32_t player) {
    const layout::Player& record = g_aiMapWorld.get()->players[player];
    std::int32_t x = record.start_x;
    const std::int32_t y = record.start_y;
    if (!AI_IsOnMap(x) || !AI_IsOnMap(y)) {
        return 0;
    }
    const CGameData* world = g_aiMapWorld;
    const std::int32_t last = static_cast<std::int32_t>(world->map_size) - 1;
    while (x < last && (world->tiles[x][y].flags & layout::kTileBlocked) != 0) {
        ++x;
    }
    return world->tiles[x][y].walk_region;
}

using ThisFn = decltype(&AI_PtrVector_Size);
S3RE_HOOK(0x0055bfc0, AI_PtrVector_Size, ThisFn, Original_AI_PtrVector_Size, AI_PtrVector_Size);

// Purpose: std::vector::size for a vector of pointers (inlined library code).
std::uint32_t __fastcall AI_PtrVector_Size(PtrVector* self, void* /*edx*/) {
    const auto* vector = self;
    if (vector->first == 0) {
        return 0;
    }
    return static_cast<std::uint32_t>((vector->last - vector->first) >> 2);
}

using CopyFn = decltype(&AI_UninitializedCopyPtrs);
S3RE_HOOK(0x0055bff0, AI_UninitializedCopyPtrs, CopyFn, Original_AI_UninitializedCopyPtrs, AI_UninitializedCopyPtrs);

// Purpose: std::uninitialized_copy for pointers (library code used when a
// vector of pointers grows).
std::uint32_t* __stdcall AI_UninitializedCopyPtrs(const std::uint32_t* first, const std::uint32_t* last,
                                                 std::uint32_t* dest) {
    for (; first != last; ++first, ++dest) {
        if (dest != nullptr) {
            *dest = *first;
        }
    }
    return dest;
}

S3RE_HOOK(0x005546c0, AI_CEvaLand_SumAllCells,decltype(&AI_CEvaLand_SumAllCells), Original_AI_CEvaLand_SumAllCells, AI_CEvaLand_SumAllCells);

// Purpose: Fills in the neighbourhood sums of every cell of the land
// evaluation grid.
void __fastcall AI_CEvaLand_SumAllCells(ai::AiLandEvaluation* self, void* /*edx*/) {
    const auto* evaluation = self;
    for (std::uint32_t y = 0; y < evaluation->height; ++y) {
        for (std::uint32_t x = 0; x < evaluation->width; ++x) {
            AI_CEvaLand_GridSumAround(self, nullptr, x, y);
        }
    }
}

}  // namespace s3re::game

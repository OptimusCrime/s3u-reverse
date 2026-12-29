// Computer-player queries about the land around a tile (computer players
// A2, session 52; Rainer\compGlobs.cpp and CompMapWorkerAgent.cpp;
// re/computer_players.md).
//
//   0x00571f60 AI::ResourceAmountOfKindAt(x, y, kind) fastcall (CX, DX,
//              stack word; ret 4): the resource amount of the tile
//              (AI_ResourceAmountAt) if its resource kind
//              (AI_ResourceKindAt) is `kind`, else 0. Both callees get
//              pointers to local copies of x and y. EAX: the amount
//              query's, or the kind query's with AX cleared (reproduced;
//              off the map those callees leave their caller's upper half).
//   0x00571fa0 AI::ResourceAmountNear(x, y, kind) fastcall (CX, DX, stack
//              word; ret 4): ResourceAmountOfKindAt summed over the tile and
//              the two hexagonal rings around it, walked with an
//              AI::WrappedPos on the AI's map size (one step in direction 4
//              to the next ring, then `ring` steps in each of the
//              directions 0..5). AX = the sum; EAX's upper half is that of
//              the last ResourceAmountOfKindAt (reproduced). Used by
//              HOUSE_GROUND_REQUEST_NOTE::CheckSite 0x5760d0 for mines.
//   0x0059a720 AI::IsFarmLand(player, x, y) fastcall (const u8* player,
//              const u16* x, stack const u16* y; ret 4): the land
//              evaluation cell of the tile (CEvaLand::GridCellOfTile on
//              g_aiLandEvaluation): 1 if its grain_land_around is above 40 (G:
//              grain land), or for a player of race word 0 (Roman) its
//              wine_land_around is at least 10 (G: wine land), or for race word 2
//              (Asian) its rice_land_percent is at least 10 (G: rice land; the raw
//              value, not rice_land_around); else 0. Caller CCentrumCheckAgent's
//              run 0x560e00 (before it tears down a woodcutter).
//   0x0058a250 AI::NextSparseMapOffset(int* index, int* dx, int* dy)
//              fastcall (ECX, stack; ret 8): for *index >= 20000 (signed)
//              dx = dy = 0 and EAX = the dx pointer; else the map offset
//              table entry (g_aiMapWorld->offsets) of *index, and *index
//              grows by *index / 32 (signed, rounded toward zero), a search
//              pattern that thins out with the distance. *index is re-read
//              after each write (the pointers may alias). EAX = the new
//              index. Caller AI::RandomPointNearSettler... 0x595050.

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "game/layout.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kMapRowTiles;
using layout::kPlayers;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall AI_ResourceAmountOfKindAt(std::uint32_t xArg, std::uint32_t yArg, std::uint32_t kind);  // below
std::uint32_t __fastcall AI_ResourceKindAt(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_map_queries.cpp
std::uint32_t __fastcall AI_ResourceAmountAt(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_map_queries.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kResourceAmountAt = 0x00599990;       // AI_ResourceAmountAt
constexpr std::uintptr_t kResourceKindAt = 0x005999e0;         // AI_ResourceKindAt
constexpr std::uintptr_t kResourceAmountOfKindAt = 0x00571f60;  // AI::ResourceAmountOfKindAt

constexpr std::uint16_t kRings = 2;
constexpr std::uint16_t kSides = 6;
constexpr std::uint32_t kToNextRing = 4;  // the step direction (x - 1, y - 1) onto the next ring

constexpr std::uint8_t kGrainLandAbove = 40;
constexpr std::uint8_t kWineLandFrom = 10;
constexpr std::uint8_t kRiceLandFrom = 10;

constexpr std::int32_t kSparseOffsets = 20000;
constexpr std::int32_t kSparseGrowth = 32;

std::uint32_t AmountOfKindAt(std::uint32_t x, std::uint32_t y, std::uint32_t kind) {
    return S3RE_CALL(kResourceAmountOfKindAt, AI_ResourceAmountOfKindAt)(x, y, kind);
}

void Step(WrappedPos* position, std::uint32_t direction) {
    position->Step(direction);
}

}  // namespace

using AmountOfKindFn = std::uint32_t(__fastcall*)(std::uint32_t x, std::uint32_t y, std::uint32_t kind);

std::uint32_t __fastcall AI_ResourceAmountOfKindAt(std::uint32_t x, std::uint32_t y, std::uint32_t kind);
std::uint32_t __fastcall AI_ResourceAmountNear(std::uint32_t x, std::uint32_t y, std::uint32_t kind);
std::uint32_t __fastcall AI_IsFarmLand(const std::uint8_t* player, const std::uint16_t* x, const std::uint16_t* y);
void __fastcall AI_NextSparseMapOffset(std::int32_t* index, void* edx, std::int32_t* dx, std::int32_t* dy);

S3RE_HOOK(0x00571f60, AI_ResourceAmountOfKindAt, decltype(&AI_ResourceAmountOfKindAt), Original_AI_ResourceAmountOfKindAt,
          AI_ResourceAmountOfKindAt);
S3RE_HOOK(0x00571fa0, AI_ResourceAmountNear, decltype(&AI_ResourceAmountNear), Original_AI_ResourceAmountNear, AI_ResourceAmountNear);
using IsFarmLandFn = decltype(&AI_IsFarmLand);
S3RE_HOOK(0x0059a720, AI_IsFarmLand, IsFarmLandFn, Original_AI_IsFarmLand, AI_IsFarmLand);
using SparseOffsetFn = decltype(&AI_NextSparseMapOffset);
S3RE_HOOK(0x0058a250, AI_NextSparseMapOffset, SparseOffsetFn, Original_AI_NextSparseMapOffset,
          AI_NextSparseMapOffset);

// Purpose: How much of a given resource (coal, iron, gold, ...) lies in
// the ground of a tile, for the computer players' mine planning (0 for
// another resource).
std::uint32_t __fastcall AI_ResourceAmountOfKindAt(std::uint32_t xArg, std::uint32_t yArg, std::uint32_t kind) {
    const auto x = static_cast<std::uint16_t>(xArg);
    const auto y = static_cast<std::uint16_t>(yArg);
    const std::uint32_t found = S3RE_CALL(kResourceKindAt, AI_ResourceKindAt)(&x, &y);
    if (static_cast<std::uint16_t>(found) != static_cast<std::uint16_t>(kind)) {
        return found & 0xffff0000u;  // AX cleared, the rest is the query's
    }
    return S3RE_CALL(kResourceAmountAt, AI_ResourceAmountAt)(&x, &y);
}

// Purpose: How much of a resource lies in the ground on and around a tile
// (two rings), for the computer players' choice of a mine site.
std::uint32_t __fastcall AI_ResourceAmountNear(std::uint32_t x, std::uint32_t y, std::uint32_t kind) {
    WrappedPos position;
    position.ConstructXywh(x, y, g_aiMapSizeX, g_aiMapSizeY);
    std::uint32_t last = AmountOfKindAt(x, y, kind);
    std::uint32_t total = last;
    for (std::uint16_t ring = 1; ring <= kRings; ++ring) {
        Step(&position, kToNextRing);
        for (std::uint16_t side = 0; side < kSides; ++side) {
            for (std::uint16_t k = 0; k < ring; ++k) {
                Step(&position, side);
                last = AmountOfKindAt(static_cast<std::uint16_t>(position.x), static_cast<std::uint16_t>(position.y),
                                      kind);
                total += last;
            }
        }
    }
    return (last & 0xffff0000u) | (total & 0xffff);  // AX: the sum
}

// Purpose: Whether the land around a tile is good farm land for the
// player's race (grain; wine for the Romans, rice for the Asians), so that
// the computer player keeps it free of a woodcutter (probably).
std::uint32_t __fastcall AI_IsFarmLand(const std::uint8_t* player, const std::uint16_t* x, const std::uint16_t* y) {
    const AiGridCell* cell = g_aiLandEvaluation->GridCellOfTile(*x, *y);
    if (cell->grain_land_around > kGrainLandAbove) {
        return 1;
    }
    // The race's low word, as the original compares it.
    const auto race = static_cast<std::uint16_t>(g_aiWorld.get()->players[*player].race);
    switch (race) {
    case Value(Race::Roman): return cell->wine_land_around >= kWineLandFrom ? 1 : 0;
    case Value(Race::Asian): return cell->rice_land_percent >= kRiceLandFrom ? 1 : 0;
    default: return 0;
    }
}

// Purpose: The next map offset of a search around a point that takes
// fewer offsets the farther it gets, for the computer players' choice of
// a random point near a settler.
void __fastcall AI_NextSparseMapOffset(std::int32_t* index, void* /*edx*/, std::int32_t* dx,
                                                std::int32_t* dy) {
    if (*index >= kSparseOffsets) {
        *dx = 0;
        *dy = 0;
        return;
    }
    *dx = g_aiMapWorld.get()->offsets[*index].dx;
    *dy = g_aiMapWorld.get()->offsets[*index].dy;  // index re-read: dx may alias it
    const std::int32_t current = *index;
    *index = current + current / kSparseGrowth;
}

}  // namespace s3re::game

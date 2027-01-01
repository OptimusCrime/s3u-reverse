// Computer-player queries about the land around a tile (Rainer\compGlobs.cpp and CompMapWorkerAgent.cpp;
// re/computer_players.md).

#include "game/ai/ai_land_queries.h"
#include "game/ai/ai_map_queries.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "game/layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

std::uint16_t AI_ResourceAmountOfKindAt(std::uint16_t x, std::uint16_t y, std::uint16_t kind);  // below

namespace {

constexpr std::uint16_t kRings = 2;
constexpr std::uint16_t kSides = 6;
constexpr std::uint32_t kToNextRing = 4;  // the step direction (x - 1, y - 1) onto the next ring

constexpr std::uint8_t kGrainLandAbove = 40;
constexpr std::uint8_t kWineLandFrom = 10;
constexpr std::uint8_t kRiceLandFrom = 10;

constexpr std::int32_t kSparseOffsets = 20000;
constexpr std::int32_t kSparseGrowth = 32;

}  // namespace

S3RE_FUNCTION(0x00571f60, AI_ResourceAmountOfKindAt);
S3RE_FUNCTION(0x00571fa0, AI_ResourceAmountNear);
S3RE_FUNCTION(0x0059a720, AI_IsFarmLand);
S3RE_FUNCTION(0x0058a250, AI_NextSparseMapOffset);

// 0x571f60: How much of a given resource (coal, iron, gold,...) lies in the ground of a tile, for the computer players'
// mine planning (0 for another resource).
std::uint16_t AI_ResourceAmountOfKindAt(std::uint16_t x, std::uint16_t y, std::uint16_t kind) {
    return AI_ResourceKindAt(x, y) == kind ? AI_ResourceAmountAt(x, y) : 0;
}

// 0x571fa0: How much of a resource lies in the ground on and around a tile (two rings), for the computer players'
// choice of a mine site.
std::uint16_t AI_ResourceAmountNear(std::uint16_t x, std::uint16_t y, std::uint16_t kind) {
    WrappedPos position;
    position.ConstructXywh(x, y, g_aiMapSizeX, g_aiMapSizeY);
    std::uint32_t total = AI_ResourceAmountOfKindAt(x, y, kind);
    for (std::uint16_t ring = 1; ring <= kRings; ++ring) {
        position.Step(kToNextRing);
        for (std::uint16_t side = 0; side < kSides; ++side) {
            for (std::uint16_t k = 0; k < ring; ++k) {
                position.Step(side);
                total += AI_ResourceAmountOfKindAt(static_cast<std::uint16_t>(position.x),
                                                   static_cast<std::uint16_t>(position.y), kind);
            }
        }
    }
    return static_cast<std::uint16_t>(total);
}

// 0x59a720: Whether the land around a tile is good farm land for the player's race (grain; wine for the Romans, rice
// for the Asians), so that the computer player keeps it free of a woodcutter (probably).
bool AI_IsFarmLand(std::uint8_t player, std::uint16_t x, std::uint16_t y) {
    const AiGridCell* cell = g_aiLandEvaluation->GridCellOfTile(x, y);
    if (cell->grain_land_around > kGrainLandAbove) {
        return true;
    }
    const auto race = static_cast<std::uint16_t>(g_aiWorld.get()->players[player].race);
    switch (race) {
    case Value(Race::Roman): return cell->wine_land_around >= kWineLandFrom;
    case Value(Race::Asian): return cell->rice_land_percent >= kRiceLandFrom;
    default: return false;
    }
}

// 0x58a250: The next map offset of a search around a point that takes fewer offsets the farther it gets (*index grows
// by a 32nd of itself), for the computer players' choice of a random point near a settler; (0, 0) at the end.
void AI_NextSparseMapOffset(std::int32_t* index, std::int32_t* dx, std::int32_t* dy) {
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

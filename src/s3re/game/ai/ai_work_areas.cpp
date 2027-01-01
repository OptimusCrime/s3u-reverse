// Where a computer player's new building should work (Rainer\CompMapWorkerAgent.cpp, re/computer_players.md "Work areas").

#include "game/ai/ai_cell_resources.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_work_areas.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/goods.h"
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
using B = BuildingType;

namespace {

constexpr std::uint16_t kNoArea = 0xffff;
constexpr std::uint32_t kCutterRadius = 6;
constexpr std::size_t kVineyardOffset = 150;  // the map offsets whose distance gives the work radius
constexpr std::size_t kFarmOffset = 300;
constexpr std::size_t kRiceFarmOffset = 400;
constexpr std::int32_t kAddressAsRadius = 1000000;
constexpr std::int32_t kRadiusMargin = 2;
constexpr std::int32_t kRiceRadiusDivisor = 4;

constexpr int kWaterworksRings = 7;
constexpr int kWaterworksSides = 4;
constexpr unsigned kCellShift = 3;

}  // namespace

std::uint32_t AI_HasSameTypeWorkAreaNear(std::uint32_t skip, const std::uint8_t* type, const std::uint8_t* player,
                                         const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t AI_FindWaterworksWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);

S3RE_FUNCTION(0x0058e390, AI_HasSameTypeWorkAreaNear);
S3RE_FUNCTION(0x0059ba90, AI_FindWaterworksWorkArea);

// 0x58e390: Whether another finished building of the same type and player already works near a place (its work area
// within twice the type's work radius), so a new work area there would overlap.
std::uint32_t AI_HasSameTypeWorkAreaNear(std::uint32_t skip, const std::uint8_t* type, const std::uint8_t* player,
                                         const std::uint16_t* x, const std::uint16_t* y) {
    const auto area = static_cast<std::uint16_t>(ai::AreaAlongRow(*x, *y));
    if (area == kNoArea) {
        return 0;
    }
    const CGameData* world = g_aiWorld;
    // Original quirk, kept: until a building of a type with a radius comes, the radius is more than any distance on the map.
    std::int32_t radius = kAddressAsRadius;
    std::uint32_t error = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        const layout::Building* building = ai::BuildingOf(id, &error);
        if (building == nullptr || (skip & 0xffff) == id || *player != building->owner ||
            *type != Value(building->art) || building->buildup != 0) {
            continue;
        }
        const std::uint32_t number = id;
        if (static_cast<std::uint16_t>(AI_BuildingArea(ai::LowWord(number))) != area) {
            continue;
        }
        switch (building->art) {  //
        case B::Woodcutter:
        case B::Stonecutter: radius = kCutterRadius; break;
        case B::Vineyard: radius = world->offsets[kVineyardOffset].distance + kRadiusMargin; break;
        case B::Farm: radius = world->offsets[kFarmOffset].distance + kRadiusMargin; break;
        case B::RiceFarm: radius = world->offsets[kRiceFarmOffset].distance / kRiceRadiusDivisor; break;
        default: break;  // the radius stays
        }
        const std::uint32_t distance = TileDistance(building->work_x, building->work_y, *x, *y);
        if (distance < static_cast<std::uint32_t>(radius + radius)) {
            return 1;
        }
    } while (error == 0);
    return 0;
}

// 0x59ba90: Looks for owned land with water in the grid cells near a computer player's waterworks, as its work area.
std::uint32_t AI_FindWaterworksWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y) {
    const std::uint16_t owner = building->owner;
    auto cellX = static_cast<std::uint16_t>(building->x >> kCellShift);
    auto cellY = static_cast<std::uint16_t>(building->y >> kCellShift);
    ai::AiLandEvaluation* const land = g_aiLandEvaluation;
    for (int ring = 1; ring <= kWaterworksRings; ++ring) {
        ++cellX;
        --cellY;
        for (int side = 0; side < kWaterworksSides; ++side) {
            constexpr std::int32_t kDx[kWaterworksSides] = {-1, 0, 1, 0};  //
            constexpr std::int32_t kDy[kWaterworksSides] = {0, 1, 0, -1};
            for (std::int32_t step = 0; step < 2 * ring; ++step) {
                const auto cx = static_cast<std::int32_t>(static_cast<std::int16_t>(cellX));
                const auto cy = static_cast<std::int32_t>(static_cast<std::int16_t>(cellY));
                if (ai::CellCentreOwner(land, cx, cy) == owner) {
                    const AiGridCell* cell = g_aiLandEvaluation->GridCell(cx, cy);
                    if (cell->stream_tiles != 0 &&
                        AI_OwnersLandHasResource(cellX, cellY, owner, Value(Good::Water)) != 0) {
                        std::uint16_t centreX = 0, centreY = 0;
                        ai::CellCentre(g_aiLandEvaluation, cx, cy, &centreX, &centreY);
                        *x = centreX;
                        *y = centreY;
                        return 1;
                    }
                }
                cellX = static_cast<std::uint16_t>(cellX + kDx[side]);
                cellY = static_cast<std::uint16_t>(cellY + kDy[side]);
            }
        }
    }
    return 0;
}

}  // namespace s3re::game

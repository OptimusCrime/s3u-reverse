// Where a computer player's new building should work (computer players,
// session 55; Rainer\CompMapWorkerAgent.cpp, re/computer_players.md "Work
// areas"). The work-area finders are dispatched by 0x573890 after a
// building is finished (farm, fishery, vineyard, rice farm, waterworks) and
// by CCentrumCheckAgent's run 0x560e00; the result goes out as SetWorkArea.
//
//   0x0058e390 AI::HasSameTypeWorkAreaNear(skip, const u8* type; stack
//              const u8* player, const u16* x, const u16* y) fastcall, ret
//              0xc: the area of (x, y) (AI::AreaAlongRow; 0xffff: AL = 0);
//              then over the buildings (AI_GetBuilding until its error
//              flag) other than `skip` (low word): a finished building of
//              the player and type in that area (AI_BuildingArea, words)
//              whose work point is closer to (x, y) (TileDistance) than
//              twice its type's work radius: AL = 1. The radius (jump
//              tables 0x58e4e8 / 0x58e4d4): woodcutter and stonecutter 6,
//              vineyard MapOffset[150].distance + 2, farm MapOffset[300]
//              .distance + 2, rice farm MapOffset[400].distance / 4 (the
//              map offsets of g_aiWorld). Any other type keeps the radius
//              register's previous value: the x pointer's address before
//              the first such building (an original quirk, reproduced; the
//              callers only ask for the five types). AL = 0 at the end; the
//              callers test AL.
//   0x0059ba90 AI::FindWaterworksWorkArea(const Building*, u16* x; stack u16*
//              y) fastcall, ret 4: rings 1..7 around the building's cell
//              (position / 8): each starts one cell further by (+1, -1)
//              and walks four sides of 2 * ring steps (-x, +y, +x, -y),
//              checking each cell before the step. The first cell
//              whose centre belongs to the building's owner
//              (AI::CellCentreOwner 0x554850), with stream tiles
//              (AiGridCell::stream_tiles) and owned water
//              (AI::OwnersLandHasResource, goods 26): its centre
//              (TileCentre 0x554880) goes to *x, *y, EAX = 1. Else 0.

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "hooks.h"
#include "msvc6/leftover_register.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;
using B = BuildingType;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall AI_BuildingArea(const std::uint16_t* building);  // ai/ai_helpers.cpp
s3re::game::ai::AiGridCell* __fastcall AI_CEvaLand_GridCell(ai::AiLandEvaluation* self, void*, std::uint32_t x, std::uint32_t y);  // ai/ai_helpers.cpp
std::uint32_t __fastcall AI_OwnersLandHasResource(std::uint32_t cellX, std::uint32_t cellY, std::uint32_t player, std::uint32_t goods);  // ai/ai_cell_resources.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kBuildingArea = 0x00599610;           // AI_BuildingArea (fastcall)
constexpr std::uintptr_t kTileDistance = 0x004ff320;           // TileDistance (stdcall)
constexpr std::uintptr_t kOwnersLandHasResource = 0x00599df0;  // AI::OwnersLandHasResource (fastcall)

constexpr std::uint16_t kNoArea = 0xffff;
constexpr std::uint32_t kCutterRadius = 6;
constexpr std::size_t kVineyardOffset = 150;  // the map offsets whose distance gives the work radius
constexpr std::size_t kFarmOffset = 300;
constexpr std::size_t kRiceFarmOffset = 400;
constexpr std::int32_t kRadiusMargin = 2;
constexpr std::int32_t kRiceRadiusDivisor = 4;

constexpr int kWaterworksRings = 7;
constexpr int kWaterworksSides = 4;
constexpr unsigned kCellShift = 3;

}  // namespace

std::uint32_t __fastcall AI_HasSameTypeWorkAreaNear(std::uint32_t skip, const std::uint8_t* type,
                                                    const std::uint8_t* player, const std::uint16_t* x,
                                                    const std::uint16_t* y);
std::uint32_t __fastcall AI_FindWaterworksWorkArea(const layout::Building* building, std::uint16_t* x,
                                                   std::uint16_t* y);

using SameTypeFn = decltype(&AI_HasSameTypeWorkAreaNear);
S3RE_HOOK(0x0058e390, AI_HasSameTypeWorkAreaNear, SameTypeFn, Original_AI_HasSameTypeWorkAreaNear,
          AI_HasSameTypeWorkAreaNear);
using WaterworksFn = decltype(&AI_FindWaterworksWorkArea);
S3RE_HOOK(0x0059ba90, AI_FindWaterworksWorkArea, WaterworksFn, Original_AI_FindWaterworksWorkArea,
          AI_FindWaterworksWorkArea);

// Purpose: Whether another finished building of the same type and player
// already works near a place (its work area within twice the type's work
// radius), so a new work area there would overlap.
std::uint32_t __fastcall AI_HasSameTypeWorkAreaNear(std::uint32_t skip, const std::uint8_t* type,
                                                    const std::uint8_t* player, const std::uint16_t* x,
                                                    const std::uint16_t* y) {
    const auto area = static_cast<std::uint16_t>(ai::AreaAlongRow(*x, *y));
    if (area == kNoArea) {
        return 0;
    }
    const CGameData* world = g_aiWorld;
    // The radius register starts as the x pointer (see the header).
    auto radius = static_cast<std::int32_t>(msvc6::PointerLeftover(x));
    std::uint32_t error = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        const layout::Building* building = ai::BuildingOf(id, &error);
        if (building == nullptr || (skip & 0xffff) == id || *player != building->owner || *type != Value(building->art) ||
            building->buildup != 0) {
            continue;
        }
        const std::uint32_t number = id;
        using BuildingAreaFn = std::uint32_t(__fastcall*)(const std::uint32_t* building);
        if (static_cast<std::uint16_t>(S3RE_CALL(kBuildingArea, AI_BuildingArea)(ai::LowWord(number))) != area) {
            continue;
        }
        switch (building->art) {  // jump tables 0x58e4e8 / 0x58e4d4
        case B::Woodcutter:
        case B::Stonecutter: radius = kCutterRadius; break;
        case B::Vineyard: radius = world->offsets[kVineyardOffset].distance + kRadiusMargin; break;
        case B::Farm: radius = world->offsets[kFarmOffset].distance + kRadiusMargin; break;
        case B::RiceFarm: radius = world->offsets[kRiceFarmOffset].distance / kRiceRadiusDivisor; break;
        default: break;  // the radius stays
        }
        const std::uint32_t distance =
            S3RE_CALL(kTileDistance, TileDistance)(building->work_x, building->work_y, *x, *y);
        if (distance < static_cast<std::uint32_t>(radius + radius)) {
            return 1;
        }
    } while (error == 0);
    return 0;
}

// Purpose: Looks for owned land with water in the grid cells near a
// computer player's waterworks, as its work area.
std::uint32_t __fastcall AI_FindWaterworksWorkArea(const layout::Building* building, std::uint16_t* x,
                                                   std::uint16_t* y) {
    const std::uint16_t owner = building->owner;
    auto cellX = static_cast<std::uint16_t>(building->x >> kCellShift);
    auto cellY = static_cast<std::uint16_t>(building->y >> kCellShift);
    ai::AiLandEvaluation* const land = g_aiLandEvaluation;
    for (int ring = 1; ring <= kWaterworksRings; ++ring) {
        ++cellX;
        --cellY;
        for (int side = 0; side < kWaterworksSides; ++side) {
            constexpr std::int32_t kDx[kWaterworksSides] = {-1, 0, 1, 0};  // jump table 0x59bc0c
            constexpr std::int32_t kDy[kWaterworksSides] = {0, 1, 0, -1};
            for (std::int32_t step = 0; step < 2 * ring; ++step) {
                const auto cx = static_cast<std::int32_t>(static_cast<std::int16_t>(cellX));
                const auto cy = static_cast<std::int32_t>(static_cast<std::int16_t>(cellY));
                if (ai::CellCentreOwner(land, cx, cy) ==
                    owner) {
                    const AiGridCell* cell = g_aiLandEvaluation->GridCell(cx, cy);
                    if (cell->stream_tiles != 0 &&
                        S3RE_CALL(kOwnersLandHasResource, AI_OwnersLandHasResource)(cellX, cellY, owner,
                                                                        Value(Good::Water)) != 0) {
                        std::uint16_t centreX = 0, centreY = 0;
                        ai::CellCentre(g_aiLandEvaluation, cx, cy, &centreX,
                                                                &centreY);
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

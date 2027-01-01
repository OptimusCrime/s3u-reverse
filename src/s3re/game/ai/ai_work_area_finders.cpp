// The work-area finders of a computer player's new production buildings (Rainer\CompMapWorkerAgent.cpp;
// re/computer_players.md "Work areas"): each looks at the land evaluation grid cells (8 x 8 tiles) in square rings around
// the building's cell and picks a cell centre as the building's work area.
//
// Ring r starts at (cell x + r, cell y - r) and walks four sides of 2r cells each: -x, +y, +x, -y, visiting each cell
// before the step. Cells outside the grid are skipped (not by the fishery, which has no bounds test).

#include "game/ai/ai_commands.h"
#include "game/ai/ai_cell_resources.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_map_queries.h"
#include "game/ai/ai_work_area_finders.h"
#include "game/ai/ai_work_areas.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/globals.h"
#include "game/layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <map>
#include <optional>

namespace s3re::game {

using namespace ai;

namespace {

// The cells by the low byte of their score, the best first (of equal ones the first found stays).
using FieldMap = std::map<std::uint8_t, SitePlace, std::greater<>>;

constexpr unsigned kCellShift = 3;
constexpr int kSides = 4;
constexpr std::int32_t kSideDx[kSides] = {-1, 0, 1, 0};
constexpr std::int32_t kSideDy[kSides] = {0, 1, 0, -1};
constexpr int kFieldRings = 3;
constexpr int kCutterRings = 5;
constexpr int kFisheryRings = 7;
constexpr std::uint32_t kPlentyOfGoods = 10;  // more in the area's stock: pick the sparsest cell
constexpr std::int32_t kFarmDistanceWeight = 8;
constexpr std::int32_t kFarmBelowPenalty = 2;
constexpr std::int32_t kFarmStraightBelowPenalty = 4;

bool InGrid(std::int32_t cellX, std::int32_t cellY) {
    const std::uint32_t width = g_aiMapSizeX >> kCellShift;
    const std::uint32_t height = g_aiMapSizeY >> kCellShift;
    return cellX >= 0 && static_cast<std::uint32_t>(cellX) < width && cellY >= 0 &&
           static_cast<std::uint32_t>(cellY) < height;
}

// Walks the rings around (cellX, cellY) and calls visit(cellX, cellY, ring)
// for every cell; visit returns true to stop.
template <typename Visit>
bool WalkRings(std::int32_t cellX, std::int32_t cellY, int rings, Visit visit) {
    for (int ring = 1; ring <= rings; ++ring) {
        ++cellX;
        --cellY;
        for (int side = 0; side < kSides; ++side) {
            for (int step = 0; step < 2 * ring; ++step) {
                if (visit(cellX, cellY, ring)) {
                    return true;
                }
                cellX += kSideDx[side];
                cellY += kSideDy[side];
            }
        }
    }
    return false;
}

// The farm-type finders' cell score: whether the cell counts, and its key.
struct FieldScore {
    bool counts;
    std::uint8_t key;
};

struct FieldCell {
    std::int32_t x, y;              // the cell
    std::int32_t centreX, centreY;  // the building's cell
    int ring;
    std::uint32_t owner;
};

using FieldScoreFn = FieldScore (*)(const FieldCell& cell);

FieldScore FarmScore(const FieldCell& cell) {
    const std::uint32_t grain = AI_CountResourceInOwnersLand(cell.x, cell.y, cell.owner, Value(Good::Grain));
    std::int32_t penalty = 0;
    if (cell.centreY >= cell.y) {
        penalty = cell.centreX == cell.x ? kFarmStraightBelowPenalty : kFarmBelowPenalty;
    }
    const std::int32_t distance = std::abs(cell.centreX - cell.x) + penalty + std::abs(cell.centreY - cell.y);
    const std::int32_t score = static_cast<std::int32_t>(grain) + kFarmDistanceWeight * (1 - distance - cell.ring);
    return {score > 0, static_cast<std::uint8_t>(score)};
}

FieldScore RiceFarmScore(const FieldCell& cell) {
    const std::uint32_t rice =
        AI_CountPlayersResourcesAround(static_cast<std::uint16_t>(cell.x), static_cast<std::uint16_t>(cell.y),
                                       static_cast<std::uint16_t>(cell.owner), Value(Good::Rice));
    return {(rice & 0xffff) != 0, static_cast<std::uint8_t>(rice)};
}

FieldScore VineyardScore(const FieldCell& cell) {
    const std::uint32_t wine = AI_CountResourceInOwnersLand(cell.x, cell.y, cell.owner, Value(Good::Wine));
    return {wine != 0, static_cast<std::uint8_t>(wine)};
}

// 0x59ac50 / AI::FindRiceFarmWorkArea / AI::FindVineyardWorkArea: the farm-type finders.
std::optional<SitePlace> FindFieldWorkArea(const layout::Building& building, FieldScoreFn score, BuildingType type) {
    FieldCell cell{};
    cell.owner = building.owner;
    cell.centreX = building.x >> kCellShift;
    cell.centreY = building.y >> kCellShift;
    FieldMap map;
    const std::uint32_t skip = AI_BuildingAt(building.x, building.y);
    WalkRings(cell.centreX, cell.centreY, kFieldRings, [&](std::int32_t cx, std::int32_t cy, int ring) {
        if (!InGrid(cx, cy)) {
            return false;
        }
        cell.x = cx;
        cell.y = cy;
        cell.ring = ring;
        const FieldScore scored = score(cell);
        const SitePlace centre = AI_CellCentre(cx, cy);
        if (!scored.counts ||
            AI_HasSameTypeWorkAreaNear(skip, Value(type), static_cast<std::uint8_t>(cell.owner), centre.x, centre.y)) {
            return false;
        }
        map.emplace(scored.key, centre);
        return false;
    });
    if (map.empty()) {
        return std::nullopt;
    }
    return map.begin()->second;
}

// 0x59a3a0 / AI::FindStonecutterWorkArea: the woodcutter and stonecutter finders.
std::optional<SitePlace> FindCutterWorkArea(const layout::Building& building, Good goods) {
    const std::uint32_t owner = building.owner;
    SiteTree tree;
    const std::uint16_t area = AI_BuildingRecordArea(&building);
    const bool plenty = AI_AreaGoodsAmount(Value(goods), area) > kPlentyOfGoods;
    std::optional<SitePlace> first;
    WalkRings(building.x >> kCellShift, building.y >> kCellShift, kCutterRings,
              [&](std::int32_t cx, std::int32_t cy, int /*ring*/) {
                  if (!InGrid(cx, cy)) {
                      return false;
                  }
                  const std::uint32_t count = AI_CountResourceInOwnersLand(cx, cy, owner, Value(goods));
                  if (count == 0) {
                      return false;
                  }
                  const SitePlace centre = AI_CellCentre(cx, cy);
                  if (!plenty) {
                      first = centre;
                      return true;
                  }
                  tree.emplace(static_cast<std::uint8_t>(count), centre);
                  return false;
              });
    if (first) {
        return first;
    }
    if (tree.empty()) {
        return std::nullopt;
    }
    return tree.begin()->second;  // the fewest
}

}  // namespace

// 0x59ac50: Picks the work area (where the farmer sows) of a computer player's new farm: the nearby cell with the most
// free grain land (and close, rather above than below the building), not overlapping another farm's. Cells are compared
// by the low byte of their score; the first cell of a score stays.
std::optional<SitePlace> AI_FindFarmWorkArea(const layout::Building& building) {
    return FindFieldWorkArea(building, &FarmScore, BuildingType::Farm);
}

S3RE_FUNCTION(0x0059ac50, AI_FindFarmWorkArea);

// 0x59b0a0: The same for a rice farm (the most rice land around the cell; no distance term).
std::optional<SitePlace> AI_FindRiceFarmWorkArea(const layout::Building& building) {
    return FindFieldWorkArea(building, &RiceFarmScore, BuildingType::RiceFarm);
}

S3RE_FUNCTION(0x0059b0a0, AI_FindRiceFarmWorkArea);

// 0x59b430: The same for a vineyard (the most wine land).
std::optional<SitePlace> AI_FindVineyardWorkArea(const layout::Building& building) {
    return FindFieldWorkArea(building, &VineyardScore, BuildingType::Vineyard);
}

S3RE_FUNCTION(0x0059b430, AI_FindVineyardWorkArea);

// 0x59a3a0: Picks a computer player's woodcutter's work area: a nearby cell with trees on the player's land: the first
// one, or with more than 10 logs in stock the one with the fewest trees.
std::optional<SitePlace> AI_FindWoodcutterWorkArea(const layout::Building& building) {
    return FindCutterWorkArea(building, Good::Log);
}

S3RE_FUNCTION(0x0059a3a0, AI_FindWoodcutterWorkArea);

// 0x59a8d0: The same for a stonecutter (a nearby cell with stones).
std::optional<SitePlace> AI_FindStonecutterWorkArea(const layout::Building& building) {
    return FindCutterWorkArea(building, Good::Stone);
}

S3RE_FUNCTION(0x0059a8d0, AI_FindStonecutterWorkArea);

// 0x59b780: Picks a computer player's fishery's work area: the nearest cell of the player's with fish around.
std::optional<SitePlace> AI_FindFisheryWorkArea(const layout::Building& building) {
    const std::uint16_t owner = building.owner;
    // 16-bit cell coordinates, sign-extended for the calls.
    const auto cellX = static_cast<std::uint16_t>(building.x >> kCellShift);
    const auto cellY = static_cast<std::uint16_t>(building.y >> kCellShift);
    std::optional<SitePlace> found;
    WalkRings(0, 0, kFisheryRings, [&](std::int32_t dx, std::int32_t dy, int /*ring*/) {
        const auto cx = static_cast<std::int16_t>(cellX + dx);
        const auto cy = static_cast<std::int16_t>(cellY + dy);
        if (AI_CellCentreOwner(cx, cy) != owner) {
            return false;
        }
        const AiGridCell* grid = g_aiLandEvaluation->GridCell(cx, cy);
        if (grid->resources_around[kGridFish] == 0) {
            return false;
        }
        found = AI_CellCentre(cx, cy);
        return true;
    });
    return found;
}

S3RE_FUNCTION(0x0059b780, AI_FindFisheryWorkArea);

void AI_SendFoundWorkArea(WorkAreaFinder finder, const layout::Building* building, std::uint32_t id, std::uint8_t owner,
                          std::uint16_t x, std::uint16_t y) {
    const SitePlace place = finder(*building).value_or(SitePlace{x, y});
    AI_SendSetWorkArea(id, owner, place.x, place.y);
}

}  // namespace s3re::game

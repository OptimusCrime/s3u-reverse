// The work-area finders of a computer player's new production buildings
// (Rainer\CompMapWorkerAgent.cpp; re/computer_players.md "Work areas"):
// each looks at the land evaluation grid cells (8 x 8 tiles) in square
// rings around the building's cell and picks a cell centre as the
// building's work area (*x, *y, EAX = 1; 0 if none). Dispatched by 0x573890
// after a building is finished and by CCentrumCheckAgent's run 0x560e00.
//
// The rings: ring r starts at (cell x + r, cell y - r) and walks four
// sides of 2r cells each: -x, +y, +x, -y (jump tables 0x59b014, 0x59b420,
// 0x59b76c, 0x59a708, 0x59ba80), visiting each cell before the step.
// Cells outside the grid (g_aiMapSize / 8) are skipped (not by the
// fishery, which has no bounds test).
//
//   0x0059ac50 AI::FindFarmWorkArea(const Building*, u16* x; stack u16* y)
//              fastcall, ret 4: rings 1..3; score = the cell's grain land
//              (CountResourceInOwnersLand 0x599a30, goods 9, low word) +
//              8 * (1 - |dx| - |dy| - ring - penalty), penalty 4 for the
//              cells straight below the building's cell, 2 for the cells
//              below that, else 0 (dx, dy: the building's cell minus the
//              cell; below = dy >= 0); TileCentre 0x554880 of the cell; a
//              score > 0 whose centre isn't near another farm's work area
//              (HasSameTypeWorkAreaNear 0x58e390, type 24, skipping the
//              building at the farm's position, AI::BuildingAt 0x599510)
//              goes into a std::map<u8 score, centre, greater<u8>> (unique
//              keys: the first cell of a score stays; the key is the score's
//              low byte). The map's first element (the highest key) is the
//              result.
//   0x0059b0a0 AI::FindRiceFarmWorkArea: the same with the score
//              CountPlayersResourcesAround 0x599f50 (goods 27 rice, the 3 x
//              3 cells around), used when its low word is not 0, no
//              distance term; type 36.
//   0x0059b430 AI::FindVineyardWorkArea: the same with
//              CountResourceInOwnersLand goods 21 (wine land); type 14.
//   0x0059a3a0 AI::FindWoodcutterWorkArea: rings 1..5; a cell counts when
//              its CountResourceInOwnersLand(goods 3, trees) low word is not
//              0. If the building's economy area (AI::BuildingRecordArea
//              0x599670) stores more than 10 logs (AI_AreaGoodsAmount
//              0x59dc10) the cells go into an AI::SiteTree (multiset,
//              ordered by the count's low byte, ascending) and the result
//              is its first element: the cell with the fewest trees (G:
//              plenty of logs, so thin out a sparse spot); otherwise the
//              first such cell is the result at once.
//   0x0059a8d0 AI::FindStonecutterWorkArea: the same with goods 2
//              (stones) for the count and the stock.
//   0x0059b780 AI::FindFisheryWorkArea: rings 1..7 without bounds test,
//              the first cell whose centre belongs to the building's owner
//              (AI::CellCentreOwner 0x554850) and whose 3 x 3 fish sum
//              (AiGridCell::resources_around[kGridFish]) is not 0.

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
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

namespace s3re::game {

using namespace ai;

// Our replacements called here.
// ai/ai_cell_resources.cpp
std::uint32_t AI_CountResourceInOwnersLand(std::uint32_t cellX, std::uint32_t cellY, std::uint32_t player,
                                           std::uint32_t goods);
// ai/ai_cell_resources.cpp
std::uint32_t AI_CountPlayersResourcesAround(const std::uint16_t* cellX, const std::uint16_t* cellY,
                                             const std::uint16_t* player, const std::uint16_t* goods);
std::uint32_t AI_BuildingAt(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_map_queries.cpp
// ai/ai_work_areas.cpp
std::uint32_t AI_HasSameTypeWorkAreaNear(std::uint32_t skip, const std::uint8_t* type, const std::uint8_t* player,
                                         const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t AI_BuildingRecordArea(const layout::Building* building);                   // ai/ai_map_queries.cpp
std::uint32_t AI_AreaGoodsAmount(const std::uint8_t* goods, const std::uint16_t* area);  // ai/ai_helpers.cpp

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

std::uint32_t CountResourceInOwnersLand(std::int32_t cellX, std::int32_t cellY, std::uint32_t owner,
                                        std::uint32_t goods) {
    return AI_CountResourceInOwnersLand(cellX, cellY, owner, goods);
}

void TileCentre(std::int32_t cellX, std::int32_t cellY, std::uint16_t* x, std::uint16_t* y) {
    using Fn = std::uint32_t (*)(std::uint32_t, std::int32_t, std::int32_t, std::uint16_t*, std::uint16_t*);
    ai::CellCentre(g_aiLandEvaluation, cellX, cellY, x, y);
}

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
    const std::uint32_t grain = CountResourceInOwnersLand(cell.x, cell.y, cell.owner, Value(Good::Grain)) & 0xffff;
    std::int32_t penalty = 0;
    if (cell.centreY >= cell.y) {
        penalty = cell.centreX == cell.x ? kFarmStraightBelowPenalty : kFarmBelowPenalty;
    }
    const std::int32_t distance = std::abs(cell.centreX - cell.x) + penalty + std::abs(cell.centreY - cell.y);
    const std::int32_t score = static_cast<std::int32_t>(grain) + kFarmDistanceWeight * (1 - distance - cell.ring);
    return {score > 0, static_cast<std::uint8_t>(score)};
}

FieldScore RiceFarmScore(const FieldCell& cell) {
    // The original passes the addresses of dwords whose low words are the
    // values (the callee reads words).
    std::uint32_t x = static_cast<std::uint32_t>(cell.x);
    std::uint32_t y = static_cast<std::uint32_t>(cell.y);
    std::uint32_t player = cell.owner;
    std::uint32_t goods = Value(Good::Rice);
    using Fn =
        std::uint32_t (*)(const std::uint32_t*, const std::uint32_t*, const std::uint32_t*, const std::uint32_t*);
    const std::uint32_t rice =
        AI_CountPlayersResourcesAround(ai::LowWord(x), ai::LowWord(y), ai::LowWord(player), ai::LowWord(goods));
    return {(rice & 0xffff) != 0, static_cast<std::uint8_t>(rice)};
}

FieldScore VineyardScore(const FieldCell& cell) {
    const std::uint32_t wine = CountResourceInOwnersLand(cell.x, cell.y, cell.owner, Value(Good::Wine));
    return {(wine & 0xffff) != 0, static_cast<std::uint8_t>(wine)};
}

// 0x59ac50 / 0x59b0a0 / 0x59b430: the farm-type finders.
std::uint32_t FindFieldWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y,
                                FieldScoreFn score, BuildingType type) {
    FieldCell cell{};
    cell.owner = building->owner;
    cell.centreX = building->x >> kCellShift;
    cell.centreY = building->y >> kCellShift;
    FieldMap map;
    const std::uint32_t skip = AI_BuildingAt(&building->x, &building->y);
    WalkRings(cell.centreX, cell.centreY, kFieldRings, [&](std::int32_t cx, std::int32_t cy, int ring) {
        if (!InGrid(cx, cy)) {
            return false;
        }
        cell.x = cx;
        cell.y = cy;
        cell.ring = ring;
        const FieldScore scored = score(cell);
        std::uint16_t centreX = 0;
        std::uint16_t centreY = 0;
        TileCentre(cx, cy, &centreX, &centreY);
        if (!scored.counts) {
            return false;
        }
        const auto player = static_cast<std::uint8_t>(cell.owner);
        const auto kind = static_cast<std::uint8_t>(Value(type));
        if ((AI_HasSameTypeWorkAreaNear(skip, &kind, &player, &centreX, &centreY) & 0xff) != 0) {
            return false;
        }
        map.emplace(scored.key, SitePlace{centreX, centreY});
        return false;
    });
    if (map.empty()) {
        return 0;
    }
    const SitePlace best = map.begin()->second;
    *x = best.x;
    *y = best.y;
    return 1;
}

// 0x59a3a0 / 0x59a8d0: the woodcutter and stonecutter finders.
std::uint32_t FindCutterWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y, Good goods) {
    const std::uint32_t owner = building->owner;
    SiteTree tree;
    const std::uint32_t area = AI_BuildingRecordArea(building);
    const auto stockGoods = static_cast<std::uint8_t>(Value(goods));
    const bool plenty = AI_AreaGoodsAmount(&stockGoods, ai::LowWord(area)) > kPlentyOfGoods;
    bool firstFound = false;
    WalkRings(building->x >> kCellShift, building->y >> kCellShift, kCutterRings,
              [&](std::int32_t cx, std::int32_t cy, int /*ring*/) {
                  if (!InGrid(cx, cy)) {
                      return false;
                  }
                  const std::uint32_t count = CountResourceInOwnersLand(cx, cy, owner, Value(goods));
                  if ((count & 0xffff) == 0) {
                      return false;
                  }
                  std::uint16_t centreX = 0;
                  std::uint16_t centreY = 0;
                  TileCentre(cx, cy, &centreX, &centreY);
                  if (!plenty) {
                      *x = centreX;
                      *y = centreY;
                      firstFound = true;
                      return true;
                  }
                  tree.emplace(static_cast<std::uint8_t>(count), SitePlace{centreX, centreY});
                  return false;
              });
    if (firstFound) {
        return 1;
    }
    if (tree.empty()) {
        return 0;
    }
    const SitePlace fewest = tree.begin()->second;
    *x = fewest.x;
    *y = fewest.y;
    return 1;
}

}  // namespace

std::uint32_t AI_FindFarmWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);
std::uint32_t AI_FindRiceFarmWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);
std::uint32_t AI_FindVineyardWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);
std::uint32_t AI_FindWoodcutterWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);
std::uint32_t AI_FindStonecutterWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);
std::uint32_t AI_FindFisheryWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);

S3RE_FUNCTION(0x0059ac50, AI_FindFarmWorkArea);
S3RE_FUNCTION(0x0059b0a0, AI_FindRiceFarmWorkArea);
S3RE_FUNCTION(0x0059b430, AI_FindVineyardWorkArea);
S3RE_FUNCTION(0x0059a3a0, AI_FindWoodcutterWorkArea);
S3RE_FUNCTION(0x0059a8d0, AI_FindStonecutterWorkArea);
S3RE_FUNCTION(0x0059b780, AI_FindFisheryWorkArea);

// Purpose: Picks the work area (where the farmer sows) of a computer
// player's new farm: the nearby cell with the most free grain land, not
// overlapping another farm's.
std::uint32_t AI_FindFarmWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y) {
    return FindFieldWorkArea(building, x, y, &FarmScore, BuildingType::Farm);
}

// Purpose: The same for a rice farm (the most rice land around the cell).
std::uint32_t AI_FindRiceFarmWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y) {
    return FindFieldWorkArea(building, x, y, &RiceFarmScore, BuildingType::RiceFarm);
}

// Purpose: The same for a vineyard (the most wine land).
std::uint32_t AI_FindVineyardWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y) {
    return FindFieldWorkArea(building, x, y, &VineyardScore, BuildingType::Vineyard);
}

// Purpose: Picks a computer player's woodcutter's work area: a nearby cell
// with trees on the player's land.
std::uint32_t AI_FindWoodcutterWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y) {
    return FindCutterWorkArea(building, x, y, Good::Log);
}

// Purpose: The same for a stonecutter (a nearby cell with stones).
std::uint32_t AI_FindStonecutterWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y) {
    return FindCutterWorkArea(building, x, y, Good::Stone);
}

// Purpose: Picks a computer player's fishery's work area: the nearest cell
// of the player's with fish around.
std::uint32_t AI_FindFisheryWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y) {
    const std::uint16_t owner = building->owner;
    // 16-bit cell coordinates, sign-extended for the calls.
    auto cellX = static_cast<std::uint16_t>(building->x >> kCellShift);
    auto cellY = static_cast<std::uint16_t>(building->y >> kCellShift);
    std::int32_t foundX = 0;
    std::int32_t foundY = 0;
    const bool found = WalkRings(0, 0, kFisheryRings, [&](std::int32_t dx, std::int32_t dy, int /*ring*/) {
        const auto cx = static_cast<std::int16_t>(cellX + dx);
        const auto cy = static_cast<std::int16_t>(cellY + dy);
        if (ai::CellCentreOwner(g_aiLandEvaluation, cx, cy) != owner) {
            return false;
        }
        const AiGridCell* grid = g_aiLandEvaluation->GridCell(cx, cy);
        if (grid->resources_around[kGridFish] == 0) {
            return false;
        }
        foundX = cx;
        foundY = cy;
        return true;
    });
    if (found) {
        std::uint16_t centreX;
        std::uint16_t centreY;
        TileCentre(foundX, foundY, &centreX, &centreY);
        *x = centreX;
        *y = centreY;
    }
    return found ? 1 : 0;
}

}  // namespace s3re::game

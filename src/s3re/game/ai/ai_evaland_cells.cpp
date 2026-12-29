// The land evaluation grid's per-cell summaries (computer players A5,
// session 54; Rainer\Cevaland.cpp, re/computer_players.md). The grid has one
// AiGridCell per 8 x 8 tiles; cell (cx, cy) covers the tiles cx * 8 ..
// cx * 8 + 7, cy * 8 .. cy * 8 + 7. All four are thiscall on the CEvaLand
// object (AiLandEvaluation) and read the map through g_aiWorld (0x7e3408).
//
//   0x005540f0 AI::CEvaLand::EvaluateCell(cx, cy), ret 8: tallies the cell's
//              tiles (y outer, x inner; coordinates are dwords, passed to
//              the callees as pointers to dword copies) and writes the
//              cell's bytes +0x00..+0x0e (AiGridCell): the flags word, and
//              by terrain class (Tile::terrain & 0xf0):
//              - water (0): the fish (AI::ResourceKindAt 0x5999e0 is 0:
//                AI::ResourceAmountAt 0x599990 is added);
//              - grass (0x10): the grass count; a stone tile adds its
//                AI::StoneAmountAt 0x599910 to the stones, else a tree
//                (AI::IsTreeAt 0x599950) counts as a tree; both then count
//                as grain land (CGameData::TileSlope 0x4faa70 < 7) or wine
//                land (>= 7); a tile without either is skipped if its flags
//                have 0x01 or 0x08 (blocked, building footprint), counts as
//                rice land if its terrain is 0x15 (swampy grass) with slope
//                < 7, else as grain or wine land like the others;
//              - mountain (0x20): ResourceAmountAt is added to the
//                resource of its ResourceKindAt (0x10 coal, 0x20 iron, 0x30
//                gold, 0x40 gems, 0x50 sulfur; jump table 0x5544c8);
//              - stream (0x60): the stream tiles.
//              The amounts (stones, the five mine resources, fish) are
//              stored as sum / 2, or 250 if the sum is above 250 (so 250
//              gives 125 and 251 gives 250: a quirk, kept); trees and
//              stream tiles as the count, at most 250; the four land
//              counts as count * 100 / tiles_per_cell (+0x14c, unsigned
//              division; truncated to a byte). The water and mountain tile
//              counts the original keeps are never stored. EAX = the last
//              quotient (grass percentage before truncation).
//   0x005540a0 AI::CEvaLand::EvaluateAllCells(): for x < width (outer), y <
//              height (inner): AI::CEvaLand::GridCell 0x554700(x, y) (its
//              result unused) and EvaluateCell(x, y); EAX = width.
//   0x005547a0 AI::CEvaLand::UpdateNextCells(): moves the cursor (+0x150,
//              +0x154) on by one cell at a time (x first, wrapping to the
//              next row and from the last row to the first), at most 64
//              cells, until 4 cells whose centre tile has an owner
//              (AI::CellCentreOwner 0x554850 is neither 0xff nor 0xffff)
//              were re-evaluated: EvaluateCell and GridSumAround 0x554530
//              on each. EAX: left over, not used by the caller.
//   0x005548b0 AI::CEvaLand::ReevaluateAroundTile(x, y), ret 8 (low words
//              used): EvaluateCell on the 3 x 3 cells around the tile's
//              cell (x / 8 - 1 .. + 1 outer, y / 8 - 1 .. + 1 inner, as
//              16-bit signed values; skipped if negative or not below
//              width / height), then GridSumAround on the same cells. EAX:
//              left over (depends on the caller's EBP), not used by any of
//              the callers (0x554980, 0x560e00, 0x59bc20 overwrite it).
//   0x0059bc20 AI::DiscountExploitedResources(player) fastcall (CX), from
//              CComputerPlayer::Step every 71 steps (Rainer\CompMapWorkerAgent.cpp):
//              for every building (AI::GetBuilding 0x58e170 from id 1 until
//              its end flag) of the player that is finished (+0x21 = 0) and
//              a woodcutter, stonecutter, forester, coal / gold / iron /
//              sulfur / gem mine or fishery: ReevaluateAroundTile at its
//              work point (mines: the building's position); then, only if
//              that point is on the building's column or row, the 3 x 3
//              sum of the resource it uses (trees +0x0f, stones +0x10,
//              resources_around: coal, gold, iron, sulfur, gems, fish; the
//              forester has none) in the building's own cell is shifted
//              right by 3, and in the player's cells (CellCentreOwner) of
//              the square rings 1..4 around it by 2, 1, 0 and "-1": x86
//              masks the shift count 0xff to 31, which clears the 4th
//              ring's sums (kept). EAX = the end flag (1).
//   0x0059c200 AI::HasForeignCellAround(const u16* x, const u16* y)
//              fastcall: 1 if one of the 3 x 3 cells around the tile's cell
//              (x / 8 - 1 .. + 1 outer, y / 8 - 1 .. + 1 inner, 16-bit
//              signed, on the grid) has a centre tile not owned by
//              g_aiPlayerNumber (CellCentreOwner, 16-bit compare) and has
//              land (flags without kGridCellNoLand); else 0.
//   0x0059c2c0 AI::FewUnownedTilesNear(const u16* x, const u16* y)
//              fastcall: counts the tiles without kTileOwned among the 3 x 3
//              tiles (x / 8 + i, y / 8 + j) and returns count <= 19: always
//              1 (bug: cell coordinates used as tile coordinates; kept, the
//              tiles are read as in the original).
//   0x005723a0 AI::MarkBuildingTypesInLandGrid() (Rainer\compGlobs.cpp):
//              for every building record (GetBuilding from id 1 to its end
//              flag) sets bit `type` in the owner's bitset (+0x24 + owner *
//              8) of the cell of its position (GridCellOfTile 0x554770);
//              types from 57 go to std::bitset's _Xran 0x559550 (throws
//              out_of_range). EAX = the end flag (1). Called once by the
//              computer player set-up 0x550a30.

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/resources.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/world.h"
#include "hooks.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Bitset_Xran(const void*, void*);  // msvc6/exceptions.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

using namespace ai;
using layout::kMapRowTiles;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall AI_CellCentreOwner(ai::AiLandEvaluation* self, void* edx, std::uint32_t bx, std::uint32_t by);  // ai/ai_small_helpers.cpp
std::uint32_t __fastcall AI_StoneAmountAt(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_map_queries.cpp
std::uint32_t __fastcall AI_IsTreeAt(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_map_queries.cpp
std::uint32_t __fastcall AI_ResourceKindAt(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_map_queries.cpp
std::uint32_t __fastcall AI_ResourceAmountAt(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_map_queries.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kStoneAmountAt = 0x00599910;     // AI::StoneAmountAt (fastcall, pointers)
constexpr std::uintptr_t kIsTreeAt = 0x00599950;          // AI::IsTreeAt (fastcall, pointers)
constexpr std::uintptr_t kResourceAmountAt = 0x00599990;  // AI::ResourceAmountAt (fastcall, pointers)
constexpr std::uintptr_t kResourceKindAt = 0x005999e0;    // AI::ResourceKindAt (fastcall, pointers)

using TileQuery = decltype(&AI_ResourceKindAt);  // (const std::uint16_t* x, const std::uint16_t* y)
constexpr std::uint32_t kCellTiles = 8;
constexpr unsigned kCellShift = 3;           // tile -> cell: / 8
constexpr std::uint32_t kSteepSlope = 7;     // TileSlope from here on: wine land, below: grain land
constexpr std::uint32_t kStoredMaximum = 250;
constexpr std::uint8_t kTileNotFree = layout::kTileBlocked | layout::kTileBuildingFootprint;
constexpr std::uint16_t kCellFlagsStart = kGridCellNoWater | kGridCellNoLand;
constexpr std::uint32_t kMaxCellsVisited = 64;  // UpdateNextCells
constexpr std::uint32_t kMaxCellsUpdated = 4;
constexpr std::uint16_t kNoOwner8 = 0xff;
constexpr std::uint16_t kNoOwner16 = 0xffff;    // CellCentreOwner off the map

// The callees read words through these pointers; the original passes
// pointers to dword copies on its stack.
std::uint32_t AskTile(TileQuery query, std::uint32_t x, std::uint32_t y) {
    const std::uint32_t copyX = x, copyY = y;
    return query(ai::LowWord(copyX), ai::LowWord(copyY));
}

// What EvaluateCell counts over a cell's 64 tiles.
struct CellTally {
    std::uint32_t resources[6] = {};  // AiGridCell::resources order (iron, coal, gold, sulfur, gems, fish)
    std::uint32_t stones = 0;
    std::uint32_t trees = 0;
    std::uint32_t stream_tiles = 0;
    std::uint32_t grain_land = 0;
    std::uint32_t wine_land = 0;
    std::uint32_t rice_land = 0;
    std::uint32_t grass = 0;
};

bool IsSteep(std::uint32_t x, std::uint32_t y) {
    return g_aiWorld->TileSlope(x, y) >= kSteepSlope;
}

void CountGrainOrWineLand(CellTally& tally, std::uint32_t x, std::uint32_t y) {
    if (IsSteep(x, y)) {
        ++tally.wine_land;
    } else {
        ++tally.grain_land;
    }
}

// 0x5541ab..0x5542f8: a grass-class tile.
void CountGrassTile(CellTally& tally, const layout::Tile& tile, std::uint32_t x, std::uint32_t y) {
    ++tally.grass;
    const auto stones = static_cast<std::uint16_t>(AskTile(S3RE_CALL(kStoneAmountAt, AI_StoneAmountAt), x, y));
    if (stones != 0) {
        tally.stones += stones;
    } else if (AskTile(S3RE_CALL(kIsTreeAt, AI_IsTreeAt), x, y) != 0) {
        ++tally.trees;
    } else if ((tile.flags & kTileNotFree) != 0) {
        return;
    } else if (tile.terrain == kTerrainSwampyGrass) {
        if (!IsSteep(x, y)) {
            ++tally.rice_land;
        }
        return;
    }
    // stone and tree tiles count as grain or wine land too
    CountGrainOrWineLand(tally, x, y);
}

// 0x5542fd..0x554389: a mountain tile (both queries are made first).
void CountMountainTile(CellTally& tally, std::uint32_t x, std::uint32_t y) {
    const auto kind = static_cast<std::uint16_t>(AskTile(S3RE_CALL(kResourceKindAt, AI_ResourceKindAt), x, y));
    const auto amount = static_cast<std::uint16_t>(AskTile(S3RE_CALL(kResourceAmountAt, AI_ResourceAmountAt), x, y));
    switch (kind) {
    case kResourceIron: tally.resources[kGridIron] += amount; break;
    case kResourceCoal: tally.resources[kGridCoal] += amount; break;
    case kResourceGold: tally.resources[kGridGold] += amount; break;
    case kResourceSulfur: tally.resources[kGridSulfur] += amount; break;
    case kResourceGems: tally.resources[kGridGems] += amount; break;
    default: break;  // 0xffff off the map
    }
}

// 0x5541e6..0x554233: a water tile.
void CountWaterTile(CellTally& tally, std::uint32_t x, std::uint32_t y) {
    if (static_cast<std::uint16_t>(AskTile(S3RE_CALL(kResourceKindAt, AI_ResourceKindAt), x, y)) == kResourceFish) {
        tally.resources[kGridFish] += static_cast<std::uint16_t>(AskTile(S3RE_CALL(kResourceAmountAt, AI_ResourceAmountAt), x, y));
    }
}

// Amounts: halved, but a sum above 250 is stored as 250 (not 125).
std::uint8_t StoredAmount(std::uint32_t sum) {
    return static_cast<std::uint8_t>(sum > kStoredMaximum ? kStoredMaximum : sum / 2);
}

std::uint8_t StoredCount(std::uint32_t count) {
    return static_cast<std::uint8_t>(count > kStoredMaximum ? kStoredMaximum : count);
}

}  // namespace

using EvaluateCellFn = std::uint32_t(__fastcall*)(ai::AiLandEvaluation* self, void* edx, std::uint32_t cellX, std::uint32_t cellY);
using EvaluationFn = std::uint32_t(__fastcall*)(ai::AiLandEvaluation* self, void* edx);
using AroundTileFn = std::uint32_t(__fastcall*)(ai::AiLandEvaluation* self, void* edx, std::uint32_t x, std::uint32_t y);

void __fastcall AI_CEvaLand_EvaluateCell(ai::AiLandEvaluation* self, void* edx, std::uint32_t cellX, std::uint32_t cellY);
void __fastcall AI_CEvaLand_EvaluateAllCells(ai::AiLandEvaluation* self, void* edx);
void __fastcall AI_CEvaLand_UpdateNextCells(ai::AiLandEvaluation* self, void* edx);
void __fastcall AI_CEvaLand_ReevaluateAroundTile(ai::AiLandEvaluation* self, void* edx, std::uint32_t x, std::uint32_t y);

S3RE_HOOK(0x005540f0, AI_CEvaLand_EvaluateCell,decltype(&AI_CEvaLand_EvaluateCell), Original_AI_CEvaLand_EvaluateCell,
          AI_CEvaLand_EvaluateCell);
S3RE_HOOK(0x005540a0, AI_CEvaLand_EvaluateAllCells,decltype(&AI_CEvaLand_EvaluateAllCells), Original_AI_CEvaLand_EvaluateAllCells,
          AI_CEvaLand_EvaluateAllCells);
S3RE_HOOK(0x005547a0, AI_CEvaLand_UpdateNextCells,decltype(&AI_CEvaLand_UpdateNextCells), Original_AI_CEvaLand_UpdateNextCells,
          AI_CEvaLand_UpdateNextCells);
S3RE_HOOK(0x005548b0, AI_CEvaLand_ReevaluateAroundTile,decltype(&AI_CEvaLand_ReevaluateAroundTile), Original_AI_CEvaLand_ReevaluateAroundTile,
          AI_CEvaLand_ReevaluateAroundTile);

// Purpose: Summarises an 8 x 8 tile block of the map for the computer
// players: whether it has land and water, how much stone, trees, ore and
// fish it holds, and how much of it suits farms, vineyards and rice fields.
void __fastcall AI_CEvaLand_EvaluateCell(ai::AiLandEvaluation* self, void* /*edx*/, std::uint32_t cellX,
                                                  std::uint32_t cellY) {
    const auto* evaluation = self;
    auto* cell = self->GridCell(cellX, cellY);
    CellTally tally;
    std::uint16_t flags = kCellFlagsStart;
    const std::uint32_t left = cellX << kCellShift, top = cellY << kCellShift;
    for (std::uint32_t y = top; y < top + kCellTiles; ++y) {
        for (std::uint32_t x = left; x < left + kCellTiles; ++x) {
            const CGameData* world = g_aiWorld;
            const layout::Tile& tile = (&world->tiles[0][0])[x * kMapRowTiles + y];
            const std::uint8_t terrainClass = tile.terrain & kTerrainClassMask;
            if (terrainClass == kTerrainClassWater) {
                flags = static_cast<std::uint16_t>((flags & ~kGridCellNoWater) | kGridCellHasWater);
                CountWaterTile(tally, x, y);
                continue;
            }
            flags = static_cast<std::uint16_t>((flags & ~kGridCellNoLand) | kGridCellHasLand);
            switch (terrainClass) {
            case kTerrainClassGrass: CountGrassTile(tally, tile, x, y); break;
            case kTerrainClassMountain: CountMountainTile(tally, x, y); break;
            case kTerrainClassStream: ++tally.stream_tiles; break;
            default: break;
            }
        }
    }
    // 0x55425f..0x5544ba: the stores, in the original's order
    cell->flags = flags;
    for (std::size_t k = 0; k < 6; ++k) {
        cell->resources[k] = StoredAmount(tally.resources[k]);
    }
    cell->stones = StoredAmount(tally.stones);
    cell->trees = StoredCount(tally.trees);
    cell->stream_tiles = StoredCount(tally.stream_tiles);
    const std::uint32_t divisor = evaluation->tiles_per_cell;
    cell->grain_land_percent = static_cast<std::uint8_t>(tally.grain_land * 100 / divisor);
    cell->wine_land_percent = static_cast<std::uint8_t>(tally.wine_land * 100 / divisor);
    cell->rice_land_percent = static_cast<std::uint8_t>(tally.rice_land * 100 / divisor);
    const std::uint32_t grassPercent = tally.grass * 100 / divisor;
    cell->grass_percent = static_cast<std::uint8_t>(grassPercent);
}

// Purpose: Evaluates every cell of the land evaluation grid (when the grid
// is made at the start of a game).
void __fastcall AI_CEvaLand_EvaluateAllCells(ai::AiLandEvaluation* self, void* /*edx*/) {
    const auto* evaluation = self;
    for (std::uint32_t x = 0; x < evaluation->width; ++x) {
        for (std::uint32_t y = 0; y < evaluation->height; ++y) {
            self->GridCell(x, y);  // result unused
            self->EvaluateCell(x, y);
        }
    }
}

// Purpose: Keeps the land evaluation up to date a little at a time: each
// computer player step re-evaluates the next few owned cells of the grid.
void __fastcall AI_CEvaLand_UpdateNextCells(ai::AiLandEvaluation* self, void* /*edx*/) {
    auto* evaluation = self;
    std::uint32_t visited = 0, updated = 0;
    do {
        if (visited >= kMaxCellsVisited) {
            break;
        }
        ++visited;
        if (++evaluation->cursor_x == evaluation->width) {
            evaluation->cursor_x = 0;
            if (++evaluation->cursor_y == evaluation->height) {
                evaluation->cursor_y = 0;
            }
        }
        const auto owner = ai::CellCentreOwner(self, evaluation->cursor_x, evaluation->cursor_y);
        if (owner == kNoOwner16 || owner == kNoOwner8) {
            continue;
        }
        ++updated;
        self->EvaluateCell(evaluation->cursor_x, evaluation->cursor_y);
        // GridSumAround gets the cursor's low words (the original pushes
        // them with leftover upper halves; the callee masks them off)
        self->GridSumAround(evaluation->cursor_x & 0xffff, evaluation->cursor_y & 0xffff);
    } while (updated < kMaxCellsUpdated);
}

namespace {

// The 3 x 3 cells around a tile's cell, on the grid (0x5548d7..0x554921 and
// 0x554929..0x554973 are the same double loop).
template <typename Visit>
void ForCellsAroundTile(const AiLandEvaluation* evaluation, std::uint32_t x, std::uint32_t y, Visit visit) {
    const auto firstX = static_cast<std::uint16_t>((static_cast<std::uint16_t>(x) >> kCellShift) - 1);
    const auto firstY = static_cast<std::uint16_t>((static_cast<std::uint16_t>(y) >> kCellShift) - 1);
    for (std::uint16_t i = 0; i < 3; ++i) {
        const auto cellX = static_cast<std::int16_t>(firstX + i);
        for (std::uint16_t j = 0; j < 3; ++j) {
            const auto cellY = static_cast<std::int16_t>(firstY + j);
            if (cellX < 0 || static_cast<std::uint32_t>(cellX) >= evaluation->width || cellY < 0 ||
                static_cast<std::uint32_t>(cellY) >= evaluation->height) {
                continue;
            }
            visit(static_cast<std::uint32_t>(cellX), static_cast<std::uint32_t>(cellY));
        }
    }
}

}  // namespace

// Purpose: Re-evaluates the land around a tile (after a building there was
// finished or removed, or its work area changed), so the computer players
// see the changed resources.
void __fastcall AI_CEvaLand_ReevaluateAroundTile(ai::AiLandEvaluation* self, void* /*edx*/, std::uint32_t x,
                                                          std::uint32_t y) {
    const auto* evaluation = self;
    ForCellsAroundTile(evaluation, x, y, [self](std::uint32_t cellX, std::uint32_t cellY) {
        self->EvaluateCell(cellX, cellY);
    });
    ForCellsAroundTile(evaluation, x, y, [self](std::uint32_t cellX, std::uint32_t cellY) {
        self->GridSumAround(cellX, cellY);
    });
}

namespace {

constexpr std::uint32_t kExploitedShift = 3;  // the building's own cell: / 8
constexpr std::uint16_t kDiscountRings = 4;   // rings 1..4 around it: / 4, / 2, / 1, cleared

// The buildings whose work uses up a resource of the land around them.
bool IsResourceBuilding(BuildingType type) {
    using B = BuildingType;
    switch (type) {
    case B::Woodcutter:
    case B::Stonecutter:
    case B::Forester:
    case B::CoalMine:
    case B::GoldMine:
    case B::IronMine:
    case B::Fishery:
    case B::SulfurMine:
    case B::GemMine: return true;
    default: return false;
    }
}

// Mines work at their own position, the others at their work point.
bool WorksAtOwnPosition(BuildingType type) {
    using B = BuildingType;
    return type == B::CoalMine || type == B::GoldMine || type == B::IronMine || type == B::SulfurMine ||
           type == B::GemMine;
}

// Shifts the cell's 3 x 3 sum of the resource the building uses right by
// `count` (jump tables 0x59bed0 and 0x59bf28; the forester has none). The
// x86 shift masks its count to 5 bits, so the 4th ring's count 3 - 4 = -1
// becomes 31 and clears the sum (deliberately reproduced).
void ShiftResourceSum(AiGridCell& cell, BuildingType type, std::uint32_t count) {
    count &= 31;
    const auto shifted = [count](std::uint16_t value) { return static_cast<std::uint16_t>(value >> count); };
    using B = BuildingType;
    switch (type) {
    case B::Woodcutter: cell.trees_around = static_cast<std::uint8_t>(cell.trees_around >> count); break;
    case B::Stonecutter: cell.stones_around = shifted(cell.stones_around); break;
    case B::CoalMine: cell.resources_around[kGridCoal] = shifted(cell.resources_around[kGridCoal]); break;
    case B::GoldMine: cell.resources_around[kGridGold] = shifted(cell.resources_around[kGridGold]); break;
    case B::IronMine: cell.resources_around[kGridIron] = shifted(cell.resources_around[kGridIron]); break;
    case B::Fishery: cell.resources_around[kGridFish] = shifted(cell.resources_around[kGridFish]); break;
    case B::SulfurMine: cell.resources_around[kGridSulfur] = shifted(cell.resources_around[kGridSulfur]); break;
    case B::GemMine: cell.resources_around[kGridGems] = shifted(cell.resources_around[kGridGems]); break;
    default: break;
    }
}

AiGridCell& CellAt(std::int32_t cellX, std::int32_t cellY) {
    return *g_aiLandEvaluation
            ->GridCell(static_cast<std::uint32_t>(cellX), static_cast<std::uint32_t>(cellY));
}

// 0x59bd4c..0x59beb0: the square rings 1..4 of cells around (cellX, cellY),
// each walked from its top-right corner: left, down, right, up (jump table
// 0x59bf18). The player's cells (owner of the centre tile) get their sum
// shifted by 3 - ring.
void DiscountRingsAround(std::int32_t cellX, std::int32_t cellY, std::uint16_t player, const layout::Building& building) {
    constexpr std::int32_t kSideX[4] = {-1, 0, 1, 0};
    constexpr std::int32_t kSideY[4] = {0, 1, 0, -1};
    std::int32_t x = cellX, y = cellY;
    std::int32_t side_length = 2;
    for (std::uint16_t ring = 1; ring <= kDiscountRings; ++ring, side_length += 2) {
        ++x;
        --y;
        for (int side = 0; side < 4; ++side) {
            for (std::int32_t step = 0; step < side_length; ++step) {
                const auto owner = ai::CellCentreOwner(g_aiLandEvaluation.get(), static_cast<std::uint32_t>(x),
                    static_cast<std::uint32_t>(y));
                if (owner == player) {
                    // the type is read again from the record for every cell
                    ShiftResourceSum(CellAt(x, y), building.art, kExploitedShift - ring);
                }
                x += kSideX[side];
                y += kSideY[side];
            }
        }
    }
}

}  // namespace

using DiscountFn = std::uint32_t(__fastcall*)(std::uint32_t player);

void __fastcall AI_DiscountExploitedResources(std::uint32_t player);

S3RE_HOOK(0x0059bc20, AI_DiscountExploitedResources, decltype(&AI_DiscountExploitedResources), Original_AI_DiscountExploitedResources,
          AI_DiscountExploitedResources);

// Purpose: Makes a computer player's land evaluation count the resources
// its woodcutters, stonecutters, mines and fisheries already work on as
// mostly used up (less and less towards the outside), so new buildings of
// those kinds are placed elsewhere. Called every 71 steps.
void __fastcall AI_DiscountExploitedResources(std::uint32_t player) {
    const auto owner = static_cast<std::uint16_t>(player);
    std::uint32_t end = 0;
    for (std::uint32_t id = 1; end == 0; ++id) {
        const layout::Building* building = ai::BuildingOf(id, &end);
        if (building == nullptr || building->owner != owner || building->buildup != 0) {
            continue;
        }
        const BuildingType type = building->art;
        if (!IsResourceBuilding(type)) {
            continue;
        }
        const bool atOwnPosition = WorksAtOwnPosition(type);
        const std::uint16_t workX = atOwnPosition ? building->x : building->work_x;
        const std::uint16_t workY = atOwnPosition ? building->y : building->work_y;
        g_aiLandEvaluation->ReevaluateAroundTile(workX, workY);
        // only when the work point is on the building's column or row
        if (workX != building->x && workY != building->y) {
            continue;
        }
        const std::int32_t cellX = building->x >> kCellShift, cellY = building->y >> kCellShift;
        ShiftResourceSum(CellAt(cellX, cellY), type, kExploitedShift);
        DiscountRingsAround(cellX, cellY, owner, *building);
    }
}

namespace {

constexpr std::uintptr_t kBitsetXran = 0x00559550;      // std::bitset::_Xran (thiscall, throws)

constexpr std::uint32_t kBuildingTypeBits = 57;   // the cells' per-player std::bitset<57>
constexpr std::uint32_t kUnownedTilesLimit = 19;  // FewUnownedTilesNear

}  // namespace

using CellPointerFn = std::uint32_t(__fastcall*)(const std::uint16_t* x, const std::uint16_t* y);
using MarkTypesFn = std::uint32_t(__cdecl*)();

std::uint32_t __fastcall AI_HasForeignCellAround(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t __fastcall AI_FewUnownedTilesNear(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t __cdecl AI_MarkBuildingTypesInLandGrid();

S3RE_HOOK(0x0059c200, AI_HasForeignCellAround, decltype(&AI_HasForeignCellAround), Original_AI_HasForeignCellAround,
          AI_HasForeignCellAround);
S3RE_HOOK(0x0059c2c0, AI_FewUnownedTilesNear, decltype(&AI_FewUnownedTilesNear), Original_AI_FewUnownedTilesNear,
          AI_FewUnownedTilesNear);
S3RE_HOOK(0x005723a0, AI_MarkBuildingTypesInLandGrid,decltype(&AI_MarkBuildingTypesInLandGrid), Original_AI_MarkBuildingTypesInLandGrid,
          AI_MarkBuildingTypesInLandGrid);

// Purpose: Whether, next to a tile's cell, there is a cell with land that
// isn't the computer player's (probably a sign that the place is at the
// border, where the AI wants to expand).
std::uint32_t __fastcall AI_HasForeignCellAround(const std::uint16_t* x, const std::uint16_t* y) {
    const ai::AiLandEvaluation* land = g_aiLandEvaluation.get();
    const auto* evaluation = land;
    const std::uint32_t width = evaluation->width, height = evaluation->height;
    const auto firstX = static_cast<std::uint16_t>((*x >> kCellShift) - 1);
    const auto firstY = static_cast<std::uint16_t>((*y >> kCellShift) - 1);
    for (std::uint16_t i = 0; i < 3; ++i) {
        const auto cellX = static_cast<std::int16_t>(firstX + i);
        if (cellX < 0 || static_cast<std::uint32_t>(cellX) >= width) {
            continue;
        }
        for (std::uint16_t j = 0; j < 3; ++j) {
            const auto cellY = static_cast<std::int16_t>(firstY + j);
            if (cellY < 0 || static_cast<std::uint32_t>(cellY) >= height) {
                continue;
            }
            const auto cx = static_cast<std::uint32_t>(static_cast<std::int32_t>(cellX));
            const auto cy = static_cast<std::uint32_t>(static_cast<std::int32_t>(cellY));
            const auto owner = ai::CellCentreOwner(g_aiLandEvaluation.get(), cx, cy);
            if (owner == g_aiPlayerNumber) {
                continue;
            }
            const auto* cell = g_aiLandEvaluation->GridCell(cx, cy);
            if ((cell->flags & kGridCellNoLand) == 0) {
                return 1;
            }
        }
    }
    return 0;
}

// Purpose: Meant to tell whether few tiles near a place are unowned, but
// always says yes: it counts the 3 x 3 tiles at (x / 8, y / 8) (cell
// coordinates used as tile coordinates), and 9 tiles never exceed the
// limit of 19 (original bug, kept).
std::uint32_t __fastcall AI_FewUnownedTilesNear(const std::uint16_t* x, const std::uint16_t* y) {
    const auto left = static_cast<std::uint16_t>(*x >> kCellShift);
    const auto top = static_cast<std::uint16_t>(*y >> kCellShift);
    const CGameData* world = g_aiWorld;
    std::uint32_t unowned = 0;
    for (std::uint16_t j = 0; j < 3; ++j) {
        const std::int32_t tileY = static_cast<std::int16_t>(top + j);
        for (std::uint16_t i = 0; i < 3; ++i) {
            const std::int32_t tileX = static_cast<std::int16_t>(left + i);
            if (((&world->tiles[0][0])[tileX * kMapRowTiles + tileY].flags & layout::kTileOwned) == 0) {
                ++unowned;
            }
        }
    }
    return static_cast<std::uint16_t>(unowned) <= kUnownedTilesLimit ? 1 : 0;
}

// Purpose: Records in the land evaluation grid which building types each
// player has in each cell (at the start of a game; later the land events
// keep it up to date).
std::uint32_t __cdecl AI_MarkBuildingTypesInLandGrid() {
    std::uint32_t end = 0;
    for (std::uint32_t id = 1; end == 0; ++id) {
        const layout::Building* building = ai::BuildingOf(id, &end);
        if (building == nullptr) {
            continue;
        }
        const std::uint32_t type = Value(building->art);
        auto* cell = g_aiLandEvaluation
                                                       ->GridCellOfTile(building->x, building->y);
        // the owner's bitset (any owner byte below 0xff indexes on, as in the original)
        std::uint32_t* bits = (&cell->building_types[0])[building->owner].words;
        if (type >= kBuildingTypeBits) {
            S3RE_CALL(kBitsetXran, msvc6::Bitset_Xran)(bits, nullptr);  // throws out_of_range
        }
        bits[type >> 5] |= 1u << (type & 31);
    }
    return end;
}

}  // namespace s3re::game

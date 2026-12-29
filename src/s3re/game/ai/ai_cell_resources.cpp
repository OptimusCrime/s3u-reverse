// Computer-player queries about the resources of the land evaluation's grid
// cells (computer players A2, session 53; Rainer\CompMapWorkerAgent.cpp,
// re/computer_players.md). A cell is a block of 8 x 8 tiles; cell (cx, cy)
// covers the tiles cx * 8 .. cx * 8 + 7, cy * 8 .. cy * 8 + 7.
//
//   0x00599df0 AI::OwnersLandHasResource(cx, cy, player, goods) fastcall
//              (ECX, EDX low words; stack dwords, low words used), ret 8:
//              walks the cell's tiles (y outer, x inner) and returns 1 at
//              the first tile owned by the player (AI::TileOwner 0x599570,
//              16-bit compare) that has the goods' resource: stone (2) if
//              AI::StoneAmountAt (0x599910, AX) is not 0 and the tile (x+2,
//              y+2) is also the player's; logs (3) if AI::IsTreeAt
//              (0x599950) and (x+1, y+1) is the player's; water (26) if the
//              tile's terrain class (Tile::terrain & 0xf0, g_aiWorld) is
//              0x60. Else 0 (other goods: always 0, after asking TileOwner
//              for every tile). The yes/no version of
//              CountResourceInOwnersLand 0x599a30. The callees get pointers
//              to dword copies of the coordinates, as in the original.
//   0x0059a380 AI::WorkCellHasTrees(building) fastcall: OwnersLandHasResource
//              (work_x / 8, work_y / 8, owner, 3) (16-bit shifts; the upper
//              halves of ECX, EDX and the player dword are the caller's
//              leftovers, which the callee masks off). EAX = its result.
//   0x0059a8b0 AI::WorkCellHasStones(building) fastcall: the same with
//              goods 2.
//   0x0059a120 AI::FindResourceCellAround(u16* x, u16* y, player, goods)
//              fastcall, ret 8: for goods 2 or 3, the cells around the
//              tile's cell (x / 8 - 1 .. + 1 outer, y / 8 - 1 .. + 1 inner;
//              16-bit signed, skipped if negative or not below the grid's
//              width / height of g_aiLandEvaluation): the first whose
//              presence byte (AiGridCell +3 stones, +4 trees; GridCell
//              0x554700 is asked for every cell on the grid, whatever the
//              goods) is set and where OwnersLandHasResource holds: its
//              centre goes to *x, *y (AI::TileCentre_554880) and EAX = 1.
//              Else EAX = 0.
//   0x00599a30 AI::CountResourceInOwnersLand(cx, cy, player, goods)
//              fastcall (ECX, EDX low words; stack dwords, low words used),
//              ret 8 (the original name, from its DebugLog text): walks the
//              cell's tiles (y outer, x inner) and, for each tile owned by
//              the player (AI::TileOwner), adds by goods: stone (2) the
//              StoneAmountAt if (x+2, y+2) is the player's too; logs (3) 1
//              for a tree if (x+1, y+1) is the player's; coal (5), gold ore
//              (6), iron ore (7), sulfur (25), gems (28) the
//              ResourceAmountAt where ResourceKindAt is 0x10, 0x30, 0x20,
//              0x50, 0x40; grain (9) 1 for a grass-class tile without tile
//              flags 0x01 / 0x08 whose TileSlope is at most 7, wine (21) the
//              same with slope at least 7 (slope 7 counts for both), rice
//              (27) the same as grain on terrain 0x15; water (26) 1 for a
//              stream tile (class 0x60). Any other goods: DebugLog
//              "RAINER - DEFAULT IN SWITCH CountResourceInOwnersLand" for
//              every owned tile (fish (8) included). AX = the sum's low
//              word; EAX's upper half is that of cx * 8 + 8 (the loop
//              bound left in EAX).
//   0x00599f50 AI::CountPlayersResourcesAround(const u16* cx, const u16*
//              cy, const u16* player, const u16* goods) fastcall, ret 8:
//              over the 3 x 3 cells around (cx - 1 .. + 1 outer, cy - 1 ..
//              + 1 inner, 16-bit signed, skipped if negative or not below
//              the grid's width / height, read from g_aiLandEvaluation at
//              the start): asks GridCell 0x554700 for the cell and, if the
//              cell's byte for the goods is not 0 (stone +3, logs +4, coal
//              +6, gold ore +7, iron ore +5, grain +0xb, wine +0xc, sulfur
//              +8, water +2, rice +0xd, gems +9), adds the low word of
//              CountResourceInOwnersLand(cell, player, goods). Other goods:
//              DebugLog "RAINER - DEFAULT IN SWITCH
//              CountPlayersResourcesAround" for each cell on the grid.
//              EAX = the sum (32 bits). The goods and player words are read
//              again for every cell, as in the original.

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/resources.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/world.h"
#include "hooks.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kMapRowTiles;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall AI_TileOwner(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_small_helpers.cpp
std::uint32_t __fastcall AI_StoneAmountAt(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_map_queries.cpp
std::uint32_t __fastcall AI_IsTreeAt(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_map_queries.cpp
s3re::game::ai::AiGridCell* __fastcall AI_CEvaLand_GridCell(ai::AiLandEvaluation* self, void*, std::uint32_t x, std::uint32_t y);  // ai/ai_helpers.cpp
std::uint32_t __fastcall AI_ResourceKindAt(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_map_queries.cpp
std::uint32_t __fastcall AI_ResourceAmountAt(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_map_queries.cpp
std::uint32_t __fastcall AI_BuildingArea(const std::uint16_t* building);  // ai/ai_helpers.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kTileOwner = 0x00599570;              // AI::TileOwner (fastcall, pointers)
constexpr std::uintptr_t kStoneAmountAt = 0x00599910;          // AI::StoneAmountAt (fastcall, pointers)
constexpr std::uintptr_t kIsTreeAt = 0x00599950;               // AI::IsTreeAt (fastcall, pointers)
constexpr std::uintptr_t kOwnersLandHasResource = 0x00599df0;  // AI::OwnersLandHasResource

constexpr std::uint16_t kGoodsStone = 2;
constexpr std::uint16_t kGoodsLog = 3;
constexpr std::uint16_t kGoodsWater = 26;
constexpr std::int32_t kCellTiles = 8;
constexpr unsigned kCellShift = 3;  // tile -> cell: / 8

// The callees read words through these pointers; the original passes dword
// stack copies (same low word).
using TileQuery = decltype(&AI_ResourceKindAt);  // (const std::uint16_t* x, const std::uint16_t* y)
using HasResourceFn = std::uint32_t(__fastcall*)(std::uint32_t cellX, std::uint32_t cellY, std::uint32_t player,
                                                 std::uint32_t goods);

bool OwnedBy(std::int32_t x, std::int32_t y, std::uint16_t player) {
    const std::uint32_t copyX = static_cast<std::uint32_t>(x), copyY = static_cast<std::uint32_t>(y);
    return static_cast<std::uint16_t>(S3RE_CALL(kTileOwner, AI_TileOwner)(ai::LowWord(copyX), ai::LowWord(copyY))) == player;
}

// The resource test of one owned tile (0x599e5e..0x599f05).
bool TileHasResource(std::int32_t x, std::int32_t y, std::uint16_t player, std::uint16_t goods) {
    const std::uint32_t copyX = static_cast<std::uint32_t>(x), copyY = static_cast<std::uint32_t>(y);
    switch (goods) {
    case kGoodsStone:
        // the stone pile reaches over (x+2, y+2): that tile must be the player's too
        return static_cast<std::uint16_t>(S3RE_CALL(kStoneAmountAt, AI_StoneAmountAt)(ai::LowWord(copyX), ai::LowWord(copyY))) != 0 &&
               OwnedBy(x + 2, y + 2, player);
    case kGoodsLog:
        return S3RE_CALL(kIsTreeAt, AI_IsTreeAt)(ai::LowWord(copyX), ai::LowWord(copyY)) != 0 && OwnedBy(x + 1, y + 1, player);
    case kGoodsWater: {
        const CGameData* world = g_aiWorld;
        return ((&world->tiles[0][0])[x * kMapRowTiles + y].terrain & kTerrainClassMask) == kTerrainClassStream;
    }
    default:
        return false;
    }
}

}  // namespace

using WorkCellFn = std::uint32_t(__fastcall*)(const layout::Building* building);

std::uint32_t __fastcall AI_OwnersLandHasResource(std::uint32_t cellX, std::uint32_t cellY, std::uint32_t player,
                                                  std::uint32_t goods);
std::uint32_t __fastcall AI_WorkCellHasTrees(const layout::Building* building);
std::uint32_t __fastcall AI_WorkCellHasStones(const layout::Building* building);
std::uint32_t __fastcall AI_FindResourceCellAround(std::uint16_t* x, std::uint16_t* y, std::uint32_t player,
                                                   std::uint32_t goods);

S3RE_HOOK(0x00599df0, AI_OwnersLandHasResource, decltype(&AI_OwnersLandHasResource), Original_AI_OwnersLandHasResource,
          AI_OwnersLandHasResource);
S3RE_HOOK(0x0059a380, AI_WorkCellHasTrees, decltype(&AI_WorkCellHasTrees), Original_AI_WorkCellHasTrees, AI_WorkCellHasTrees);
S3RE_HOOK(0x0059a8b0, AI_WorkCellHasStones, decltype(&AI_WorkCellHasStones), Original_AI_WorkCellHasStones, AI_WorkCellHasStones);

std::uint32_t __fastcall AI_CountResourceInOwnersLand(std::uint32_t cellX, std::uint32_t cellY, std::uint32_t player,
                                                      std::uint32_t goods);
std::uint32_t __fastcall AI_CountPlayersResourcesAround(const std::uint16_t* cellX, const std::uint16_t* cellY,
                                                        const std::uint16_t* player, const std::uint16_t* goods);

S3RE_HOOK(0x00599a30, AI_CountResourceInOwnersLand, decltype(&AI_CountResourceInOwnersLand), Original_AI_CountResourceInOwnersLand,
          AI_CountResourceInOwnersLand);
using CountAroundFn = decltype(&AI_CountPlayersResourcesAround);
S3RE_HOOK(0x00599f50, AI_CountPlayersResourcesAround, CountAroundFn, Original_AI_CountPlayersResourcesAround,
          AI_CountPlayersResourcesAround);
using FindCellFn = decltype(&AI_FindResourceCellAround);
S3RE_HOOK(0x0059a120, AI_FindResourceCellAround, FindCellFn, Original_AI_FindResourceCellAround,
          AI_FindResourceCellAround);

// Purpose: Whether a computer player's land in a grid cell holds stone,
// trees or water, so that a stonecutter, woodcutter or well placed there
// would have work.
std::uint32_t __fastcall AI_OwnersLandHasResource(std::uint32_t cellX, std::uint32_t cellY, std::uint32_t player,
                                                  std::uint32_t goods) {
    const std::int32_t left = static_cast<std::int32_t>(cellX & 0xffff) * kCellTiles;
    const std::int32_t top = static_cast<std::int32_t>(cellY & 0xffff) * kCellTiles;
    const auto owner = static_cast<std::uint16_t>(player);
    const auto kind = static_cast<std::uint16_t>(goods);
    for (std::int32_t y = top; y < top + kCellTiles; ++y) {
        for (std::int32_t x = left; x < left + kCellTiles; ++x) {
            if (OwnedBy(x, y, owner) && TileHasResource(x, y, owner, kind)) {
                return 1;
            }
        }
    }
    return 0;
}

namespace {

std::uint32_t WorkCellHas(const layout::Building* building, std::uint32_t goods) {
    const std::uint32_t cellX = static_cast<std::uint16_t>(building->work_x >> kCellShift);
    const std::uint32_t cellY = static_cast<std::uint16_t>(building->work_y >> kCellShift);
    return S3RE_CALL(kOwnersLandHasResource, AI_OwnersLandHasResource)(cellX, cellY, building->owner, goods);
}

}  // namespace

// Purpose: Whether a computer player's woodcutter still has trees on its
// own land in its work area's cell (before the AI looks for a new area).
std::uint32_t __fastcall AI_WorkCellHasTrees(const layout::Building* building) {
    return WorkCellHas(building, kGoodsLog);
}

// Purpose: Whether a computer player's stonecutter still has stone on its
// own land in its work area's cell.
std::uint32_t __fastcall AI_WorkCellHasStones(const layout::Building* building) {
    return WorkCellHas(building, kGoodsStone);
}

// Purpose: Finds a grid cell next to a tile where the computer player's land
// has stone or trees, and moves the tile to that cell's centre (probably a
// new work area for a stonecutter or woodcutter).
std::uint32_t __fastcall AI_FindResourceCellAround(std::uint16_t* x, std::uint16_t* y, std::uint32_t player,
                                                   std::uint32_t goods) {
    ai::AiLandEvaluation* const land = g_aiLandEvaluation;
    const auto* evaluation = land;
    const std::uint32_t width = evaluation->width, height = evaluation->height;
    const auto firstX = static_cast<std::uint16_t>((*x >> kCellShift) - 1);
    const auto firstY = static_cast<std::uint16_t>((*y >> kCellShift) - 1);
    for (std::uint16_t i = 0; i < 3; ++i) {
        const auto cellX = static_cast<std::int16_t>(firstX + i);
        for (std::uint16_t j = 0; j < 3; ++j) {
            const auto cellY = static_cast<std::int16_t>(firstY + j);
            if (cellX < 0 || static_cast<std::uint32_t>(cellX) >= width || cellY < 0 ||
                static_cast<std::uint32_t>(cellY) >= height) {
                continue;
            }
            const AiGridCell* cell = land->GridCell(cellX, cellY);
            std::uint8_t present = 0;
            switch (static_cast<std::uint16_t>(goods)) {
            case kGoodsStone: present = cell->stones; break;
            case kGoodsLog: present = cell->trees; break;
            default: continue;
            }
            if (present == 0) {
                continue;
            }
            if (S3RE_CALL(kOwnersLandHasResource, AI_OwnersLandHasResource)(static_cast<std::uint16_t>(cellX),
                                                                        static_cast<std::uint16_t>(cellY), player,
                                                                        goods) != 0) {
                ai::CellCentre(g_aiLandEvaluation, cellX, cellY, x, y);
                return 1;
            }
        }
    }
    return 0;
}

namespace {

constexpr std::uintptr_t kResourceAmountAt = 0x00599990;  // AI::ResourceAmountAt (fastcall, pointers)
constexpr std::uintptr_t kResourceKindAt = 0x005999e0;    // AI::ResourceKindAt (fastcall, pointers)
constexpr std::uintptr_t kCountResourceInOwnersLand = 0x00599a30;

constexpr std::uint32_t kFieldSlope = 7;  // grain and rice up to 7, wine from 7
constexpr std::uint8_t kTileNotFree = layout::kTileBlocked | layout::kTileBuildingFootprint;

std::uint32_t AskTile(TileQuery query, std::int32_t x, std::int32_t y) {
    const std::uint32_t copyX = static_cast<std::uint32_t>(x), copyY = static_cast<std::uint32_t>(y);
    return query(ai::LowWord(copyX), ai::LowWord(copyY));
}

// The amount of a mine resource of the given kind on the tile, else 0.
std::uint32_t ResourceOfKind(std::int32_t x, std::int32_t y, std::uint8_t kind) {
    if (static_cast<std::uint16_t>(AskTile(S3RE_CALL(kResourceKindAt, AI_ResourceKindAt), x, y)) != kind) {
        return 0;
    }
    return static_cast<std::uint16_t>(AskTile(S3RE_CALL(kResourceAmountAt, AI_ResourceAmountAt), x, y));
}

// Field land (0x599cd5..0x599d43): a grass-class tile (or swampy grass
// 0x15 for rice) without tile flags 0x01 / 0x08 whose slope is at most 7
// (grain, rice) or at least 7 (wine).
bool IsFieldLand(std::int32_t x, std::int32_t y, bool swampyGrass, bool steep) {
    const CGameData* world = g_aiWorld;
    const layout::Tile& tile = (&world->tiles[0][0])[x * kMapRowTiles + y];
    const bool ground = swampyGrass ? tile.terrain == kTerrainSwampyGrass
                                    : (tile.terrain & kTerrainClassMask) == kTerrainClassGrass;
    if (!ground || (tile.flags & kTileNotFree) != 0) {
        return false;
    }
    const std::uint32_t slope = g_aiWorld->TileSlope(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y));
    return steep ? slope >= kFieldSlope : slope <= kFieldSlope;
}

// What one tile owned by the player adds (the switch at 0x599aab, jump
// table 0x599d9c).
std::uint32_t TileResource(std::int32_t x, std::int32_t y, std::uint16_t player, std::uint16_t goods) {
    switch (goods) {
    case Value(Good::Stone): {
        // the stone pile reaches over (x+2, y+2): that tile must be the player's too
        const auto amount = static_cast<std::uint16_t>(AskTile(S3RE_CALL(kStoneAmountAt, AI_StoneAmountAt), x, y));
        return amount != 0 && OwnedBy(x + 2, y + 2, player) ? amount : 0;
    }
    case Value(Good::Log): return AskTile(S3RE_CALL(kIsTreeAt, AI_IsTreeAt), x, y) != 0 && OwnedBy(x + 1, y + 1, player) ? 1 : 0;
    case Value(Good::Coal): return ResourceOfKind(x, y, kResourceCoal);
    case Value(Good::GoldOre): return ResourceOfKind(x, y, kResourceGold);
    case Value(Good::IronOre): return ResourceOfKind(x, y, kResourceIron);
    case Value(Good::Sulfur): return ResourceOfKind(x, y, kResourceSulfur);
    case Value(Good::Gems): return ResourceOfKind(x, y, kResourceGems);
    case Value(Good::Grain): return IsFieldLand(x, y, /*swampyGrass=*/false, /*steep=*/false) ? 1 : 0;
    case Value(Good::Wine): return IsFieldLand(x, y, /*swampyGrass=*/false, /*steep=*/true) ? 1 : 0;
    case Value(Good::Rice): return IsFieldLand(x, y, /*swampyGrass=*/true, /*steep=*/false) ? 1 : 0;
    case Value(Good::Water): {
        const CGameData* world = g_aiWorld;
        const std::uint8_t terrain = (&world->tiles[0][0])[x * kMapRowTiles + y].terrain;
        return (terrain & kTerrainClassMask) == kTerrainClassStream ? 1 : 0;
    }
    default: GameDebugLog(texts::kAiCountResourceDefault); return 0;
    }
}

}  // namespace

// Purpose: How much of a resource (stone, trees, ore, field land, water) a
// computer player's own land in a grid cell holds, to rate places for the
// buildings that use it.
std::uint32_t __fastcall AI_CountResourceInOwnersLand(std::uint32_t cellX, std::uint32_t cellY, std::uint32_t player,
                                                      std::uint32_t goods) {
    const std::int32_t left = static_cast<std::int32_t>(cellX & 0xffff) * kCellTiles;
    const std::int32_t top = static_cast<std::int32_t>(cellY & 0xffff) * kCellTiles;
    const auto owner = static_cast<std::uint16_t>(player);
    const auto kind = static_cast<std::uint16_t>(goods);
    std::uint32_t sum = 0;
    for (std::int32_t y = top; y < top + kCellTiles; ++y) {
        for (std::int32_t x = left; x < left + kCellTiles; ++x) {
            if (OwnedBy(x, y, owner)) {
                sum += TileResource(x, y, owner, kind);
            }
        }
    }
    // AX = the sum; the upper half is that of the inner loop's bound (left + 8)
    const auto bound = static_cast<std::uint32_t>(left + kCellTiles);
    return (bound & 0xffff0000u) | (sum & 0xffff);
}

namespace {

// AiGridCell's byte that says whether the cell has any of the goods'
// resource (jump table 0x59a0d4); nullptr for goods without one.
const std::uint8_t* PresenceByte(const AiGridCell& cell, std::uint16_t goods) {
    switch (goods) {
    case Value(Good::Stone): return &cell.stones;
    case Value(Good::Log): return &cell.trees;
    case Value(Good::Coal): return &cell.resources[kGridCoal];
    case Value(Good::GoldOre): return &cell.resources[kGridGold];
    case Value(Good::IronOre): return &cell.resources[kGridIron];
    case Value(Good::Grain): return &cell.grain_land_percent;
    case Value(Good::Wine): return &cell.wine_land_percent;
    case Value(Good::Sulfur): return &cell.resources[kGridSulfur];
    case Value(Good::Water): return &cell.stream_tiles;
    case Value(Good::Rice): return &cell.rice_land_percent;
    case Value(Good::Gems): return &cell.resources[kGridGems];
    default: return nullptr;
    }
}

}  // namespace

// Purpose: How much of a resource a computer player's land holds in and
// around a grid cell (the 3 x 3 cells), skipping cells the land evaluation
// says have none; used to rate building places.
std::uint32_t __fastcall AI_CountPlayersResourcesAround(const std::uint16_t* cellX, const std::uint16_t* cellY,
                                                        const std::uint16_t* player, const std::uint16_t* goods) {
    const auto* evaluation = g_aiLandEvaluation.get();
    const std::uint32_t width = evaluation->width, height = evaluation->height;
    const auto firstX = static_cast<std::uint16_t>(*cellX - 1);
    const auto firstY = static_cast<std::uint16_t>(*cellY - 1);
    std::uint32_t sum = 0;
    for (std::uint16_t i = 0; i < 3; ++i) {
        const auto x = static_cast<std::int16_t>(firstX + i);
        for (std::uint16_t j = 0; j < 3; ++j) {
            const auto y = static_cast<std::int16_t>(firstY + j);
            if (x < 0 || static_cast<std::uint32_t>(x) >= width || y < 0 || static_cast<std::uint32_t>(y) >= height) {
                continue;
            }
            const AiGridCell* cell = g_aiLandEvaluation->GridCell(x, y);
            const std::uint16_t kind = *goods;  // read again for every cell, as the original does
            const std::uint8_t* present = PresenceByte(*cell, kind);
            if (present == nullptr) {
                GameDebugLog(texts::kAiCountAroundDefault);
                continue;
            }
            if (*present == 0) {
                continue;
            }
            sum += static_cast<std::uint16_t>(S3RE_CALL(kCountResourceInOwnersLand, AI_CountResourceInOwnersLand)(
                static_cast<std::uint16_t>(x), static_cast<std::uint16_t>(y), *player, kind));
        }
    }
    return sum;
}

// ---------------------------------------------------------------------------
// Trees and stones near the computer player's fields (session 55)
// ---------------------------------------------------------------------------
//
//   0x0059a260 AI::FindTreesNearOwnFields(u16* x, u16* y) fastcall: the
//              area of (x, y) (AI::AreaAlongRow; 0xffff: EAX = 0); then for
//              the buildings 1, 2, ... (AI_GetBuilding until its error
//              flag): a finished (buildup 0) farm, vineyard or rice farm of
//              g_aiPlayerNumber in that area (AI_BuildingArea, 16-bit
//              compare) whose work point is closer than 30 (TileDistance)
//              to (*x, *y) and whose grid cell (GridCellOfTile) has trees
//              around (AiGridCell::trees_around): *x, *y = the work point,
//              and if AI::FindResourceCellAround(x, y, player, logs) finds
//              a cell, EAX = 1. Else the search goes on, measuring from the
//              work point just tried (the original keeps it in *x, *y).
//              EAX = 0 at the end. The player dword's upper half is that
//              of the grid cell's address (left in EAX by `movzx ax`).
//   0x0059a7a0 AI::FindStonesNearOwnFields(u16* x, u16* y) fastcall: the
//              same within 45 tiles, with stones around
//              (AiGridCell::stones_around, a word), the building's owner
//              byte as the player and goods stone.

using FindNearFieldsFn = std::uint32_t(__fastcall*)(std::uint16_t* x, std::uint16_t* y);

std::uint32_t __fastcall AI_FindTreesNearOwnFields(std::uint16_t* x, std::uint16_t* y);
std::uint32_t __fastcall AI_FindStonesNearOwnFields(std::uint16_t* x, std::uint16_t* y);

S3RE_HOOK(0x0059a260, AI_FindTreesNearOwnFields, decltype(&AI_FindTreesNearOwnFields), Original_AI_FindTreesNearOwnFields,
          AI_FindTreesNearOwnFields);
S3RE_HOOK(0x0059a7a0, AI_FindStonesNearOwnFields, decltype(&AI_FindStonesNearOwnFields), Original_AI_FindStonesNearOwnFields,
          AI_FindStonesNearOwnFields);

namespace {

constexpr std::uintptr_t kBuildingArea = 0x00599610;           // AI_BuildingArea (fastcall)
constexpr std::uintptr_t kTileDistance = 0x004ff320;           // TileDistance (stdcall)
constexpr std::uintptr_t kFindResourceCellAround = 0x0059a120;  // AI::FindResourceCellAround

constexpr std::uint16_t kNoArea = 0xffff;
constexpr std::uint32_t kTreeSearchDistance = 30;
constexpr std::uint32_t kStoneSearchDistance = 45;

bool IsFieldBuilding(BuildingType art) {
    return art == BuildingType::RiceFarm || art == BuildingType::Vineyard ||
           art == BuildingType::Farm;
}

// The shared search of 0x59a260 / 0x59a7a0.
std::uint32_t FindNearOwnFields(std::uint16_t* x, std::uint16_t* y, bool stones, std::uint32_t maxDistance) {
    const auto area = static_cast<std::uint16_t>(ai::AreaAlongRow(*x, *y));
    if (area == kNoArea) {
        return 0;
    }
    std::uint32_t error = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        const auto* building =
            ai::BuildingOf(id, &error);
        if (building == nullptr || building->owner != g_aiPlayerNumber || building->buildup != 0 ||
            !IsFieldBuilding(building->art)) {
            continue;
        }
        const std::uint32_t number = id;
        if (static_cast<std::uint16_t>(S3RE_CALL(kBuildingArea, AI_BuildingArea)(ai::LowWord(number))) != area) {
            continue;
        }
        const std::uint32_t distance =
            S3RE_CALL(kTileDistance, TileDistance)(building->work_x, building->work_y, *x, *y);
        if (distance >= maxDistance) {
            continue;
        }
        const auto* cell =
            static_cast<const AiGridCell*>(g_aiLandEvaluation
                                               ->GridCellOfTile(building->work_x, building->work_y));
        if (stones ? cell->stones_around == 0 : cell->trees_around == 0) {
            continue;
        }
        *x = building->work_x;
        *y = building->work_y;
        const std::uint8_t player = stones ? building->owner : g_aiPlayerNumber.get();
        if (S3RE_CALL(kFindResourceCellAround, AI_FindResourceCellAround)(x, y, player,
                                                                    stones ? kGoodsStone : kGoodsLog) != 0) {
            return 1;
        }
    } while (error == 0);
    return 0;
}

}  // namespace

// Purpose: Finds trees next to the computer player's farms, vineyards or
// rice farms near a tile, as a work area for a woodcutter (probably to
// clear the trees off the field land).
std::uint32_t __fastcall AI_FindTreesNearOwnFields(std::uint16_t* x, std::uint16_t* y) {
    return FindNearOwnFields(x, y, /*stones=*/false, kTreeSearchDistance);
}

// Purpose: The same for stones, as a work area for a stonecutter.
std::uint32_t __fastcall AI_FindStonesNearOwnFields(std::uint16_t* x, std::uint16_t* y) {
    return FindNearOwnFields(x, y, /*stones=*/true, kStoneSearchDistance);
}

}  // namespace s3re::game

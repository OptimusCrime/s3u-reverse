// GLOBAL_EXPAND_EMPIRE_AGENT (kind 3; Rainer\CompGExpand.cpp): the agent
// that places small towers to expand the computer player's land
// (computer players A6, session 56; re/computer_players.md "The expand
// agent").
//
//   0x0056cd20 GLOBAL_EXPAND_EMPIRE_AGENT::Run(), slot 8: only when a small
//              tower was taken for building (g_aiPlayerData->value.best[57 + 15]
//              .score, the candidate StartBestBuilding 0x551a70 moved
//              there): clears that score, steps military_cursor (dword) to
//              the next garrisoned military building of the player
//              (AI::NextGarrisonedMilitaryBuilding 0x571ee0, & 0xffff;
//              0xffff = none: stop) and calls MakeBuildOrders(its x, its y,
//              AI::TerritoryRadius 0x58ed30 of its type). EAX is not used
//              (CComputerPlayer::RunAgents 0x551590 ignores slot 8's).
//   0x0056cd90 GLOBAL_EXPAND_EMPIRE_AGENT::MakeBuildOrders(x, y, radius),
//              ret 0xc: decides where a small tower goes, from the building
//              at (x, y) whose territory has `radius`:
//              1. area = AI::AreaAlongRow(x, y) (0xffff: AX = 0), region =
//                 the low byte of AI::WalkRegionAlongRow(x, y); a
//                 WrappedPos on the AI's map at (x, y).
//              2. If the area node's steps_since_expansion is above 4200:
//                 for each direction 0..5 the position radius + 5 steps
//                 away from (x, y) (WrappedPos::Advance; off the map:
//                 next direction) is taken if its area (AreaInDirection
//                 with direction 0xffff: no stepping) is another one than
//                 `area`, its walk region is `region`, the tile is not
//                 another player's (or AI::FewUnownedTilesNear says 0,
//                 which it never does) and AI::HasForeignCellAround is
//                 set. None: AX = 0.
//              3. Otherwise one random direction (CGameData::Random % 6),
//                 the same checks (AreaInDirection with that direction, no
//                 owner test); failing: AX = 0. Then a random choice
//                 between building the tower there at once and first
//                 looking for resources: every kind of site the area has
//                 none of (empty site trees: trees, stones, iron, coal,
//                 gold, fish, water, farmland; by race vineyards, gems,
//                 rice land and sulfur) is one more option (DebugLog per
//                 kind); Random % options == 0 builds at once, unless
//                 there are no tree or no stone sites. Looking for
//                 resources walks the grid cells cx0 + i, cy0 + j (i, j in
//                 -R..R, R = g_aiPlayerSetup +0xc2, cx0/cy0 the position's
//                 cell) on the grid, with another area and the same walk
//                 region at the cell centre, not another player's (see 2),
//                 for the first cell with the wanted resource (trees > 10
//                 when there are no tree sites, else stones > 10 when no
//                 stone sites, else water, fish, by race rice land /
//                 sulfur / gems / vineyard land, coal, iron, gold,
//                 farmland). Found: the tower is built; none: DebugLog
//                 with the area and AX = 0.
//              Building the tower: unless a small tower note is within 24
//              (AI::HasSiteNoteNear 0x571c40), a T_DO_BUILD_HOUSE_NOTE
//              (small tower, the position, value 32) is added as a root
//              note (CComputerPlayer::AddNote 0x551270, requester 0). AX =
//              100. Out of memory: Win32::ThrowOutOfMemory("notePtr",
//              CompGExpand.cpp, line 538).
//
// Quirks kept (re/computer_players.md): the resource search only decides
// whether to build; the tower goes to the advanced position, not to the
// cell found. The upper halves of the arguments the original pushes are
// register leftovers; every callee reads only the low words (checked), so
// ours pass the values.

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "game/world.h"
#include "hooks.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall AI_WalkRegionAlongRow(std::uint32_t xArg, std::uint32_t yArg);  // ai/ai_map_queries.cpp
std::uint32_t __fastcall AI_AreaInDirection(const std::uint16_t* x, const std::uint16_t* y, const std::uint16_t* direction);  // ai/ai_map_queries.cpp
std::uint32_t __fastcall AI_CellCentreOwner(ai::AiLandEvaluation* self, void* edx, std::uint32_t bx, std::uint32_t by);  // ai/ai_small_helpers.cpp
s3re::game::ai::AiGridCell* __fastcall AI_CEvaLand_GridCell(ai::AiLandEvaluation* self, void*, std::uint32_t x, std::uint32_t y);  // ai/ai_helpers.cpp
std::uint32_t __fastcall AI_HasSiteNoteNear(std::uint32_t type, std::uint32_t x, std::uint32_t y, std::uint32_t distance);  // ai/ai_site_notes.cpp
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp
std::uint16_t __fastcall AI_NextGarrisonedMilitaryBuilding(std::uint32_t startArg, std::uint32_t playerArg);  // ai/ai_site_queries.cpp
s3re::game::layout::Building* __fastcall AI_BuildingIfUsed_58e1c0(std::uint32_t id);  // ai/ai_small_helpers.cpp
std::uint32_t __fastcall AI_TerritoryRadius(const std::uint16_t* type);  // ai/ai_map_queries.cpp
std::uint32_t __fastcall AI_FewUnownedTilesNear(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_evaland_cells.cpp
std::uint32_t __fastcall AI_TileOwner(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_small_helpers.cpp
std::uint32_t __fastcall AI_HasForeignCellAround(const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_evaland_cells.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kNextGarrisonedMilitaryBuilding = 0x00571ee0;  // fastcall (start, player)
constexpr std::uintptr_t kBuildingIfUsed = 0x0058e1c0;                  // fastcall (id)
constexpr std::uintptr_t kTerritoryRadius = 0x0058ed30;                 // fastcall (const u16* type)
constexpr std::uintptr_t kMakeBuildOrders = 0x0056cd90;
constexpr std::uintptr_t kWalkRegionAlongRow = 0x00599870;   // fastcall (x, y)
constexpr std::uintptr_t kAreaInDirection = 0x00599760;      // fastcall (const u16* x, const u16* y, const u16* direction)
constexpr std::uintptr_t kTileOwner = 0x00599570;            // fastcall (const u16* x, const u16* y)
constexpr std::uintptr_t kFewUnownedTilesNear = 0x0059c2c0;  // fastcall (const u16* x, const u16* y)
constexpr std::uintptr_t kHasForeignCellAround = 0x0059c200;  // fastcall (const u16* x, const u16* y)
constexpr std::uintptr_t kCellCentreOwner = 0x00554850;      // stdcall (cell x, cell y)
constexpr std::uintptr_t kHasSiteNoteNear = 0x00571c40;      // fastcall (type, x; y, distance)
constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;     // Win32::ThrowOutOfMemory (never returns)
constexpr std::uintptr_t kAddNote = 0x00551270;              // CComputerPlayer::AddNote (thiscall)

constexpr std::uint16_t kNone = 0xffff;
constexpr std::uint8_t kNoOwner = 0xff;
constexpr std::uint32_t kLongNotExpanded = 4200;  // steps_since_expansion above this: look in every direction
constexpr std::uint32_t kDirections = 6;
constexpr std::uint32_t kExtraSteps = 5;         // beyond the territory radius
constexpr std::uint16_t kNoStepping = 0xffff;   // AreaInDirection's direction: no step (above 5)
constexpr std::uint32_t kTowerNoteDistance = 24;
constexpr std::uint32_t kTowerNoteValue = 32;
constexpr std::uint32_t kNoteLine = 538;  // CompGExpand.cpp
constexpr std::uint16_t kRootNote = kNoNote;
constexpr const BlackBoardAgent* kNoRequester = nullptr;
constexpr std::int32_t kTilesPerCellShift = 3;  // 8 x 8 tiles per grid cell
constexpr std::int32_t kCellCentre = 4;
// Resource amounts a cell needs (GridSumAround's sums, AiGridCell).
constexpr std::uint8_t kManyTrees = 10;
constexpr std::uint16_t kManyStones = 10;
constexpr std::uint16_t kSomeResource = 3;
constexpr std::uint8_t kSomeLand = 3;
constexpr std::uint8_t kMuchFarmland = 20;

// AiArea::site_trees by the kind of site they hold (the map worker's
// T_MAP_WORKER_AGENT::MakeBuildOrders 0x57ce90 takes the sites of these
// building types from them).
enum SiteKind : std::size_t {
    kTreeSites = 0,       // woodcutter
    kStoneSites = 1,      // stonecutter
    kIronSites = 2,       // iron mine
    kCoalSites = 3,       // coal mine
    kGoldSites = 4,       // gold mine
    kSulfurSites = 5,     // sulfur mine
    kGemSites = 6,        // gem mine
    kFishSites = 7,       // fishery
    kWaterSites = 8,      // waterworks
    kFarmlandSites = 15,  // farm
    kVineyardSites = 24,  // vineyard
    kRiceSites = 29,      // rice farm
};

std::uint32_t SiteCount(const AiAreaNode* data, SiteKind kind) {
    return data->value.site_trees[kind].size;
}

std::uint32_t WalkRegionAlongRow(std::uint32_t x, std::uint32_t y) {
    return S3RE_CALL(kWalkRegionAlongRow, AI_WalkRegionAlongRow)(x, y);
}

using TileQuery = decltype(&AI_TileOwner);  // (const std::uint16_t* x, const std::uint16_t* y)

std::uint32_t AskTile(TileQuery query, std::uint16_t x, std::uint16_t y) {
    return query(&x, &y);
}

std::uint32_t Advance(WrappedPos* pos, std::uint32_t direction, std::uint32_t count) {
    return pos->Advance(direction, count);
}

std::uint16_t AreaInDirection(const WrappedPos& pos, std::uint16_t direction) {
    const auto x = static_cast<std::uint16_t>(pos.x);
    const auto y = static_cast<std::uint16_t>(pos.y);
    return static_cast<std::uint16_t>(S3RE_CALL(kAreaInDirection, AI_AreaInDirection)(&x, &y, &direction));
}

std::uint32_t Random() {
    return g_aiWorld->Random();
}

// The tile owner is another player's (not free, not ours) and
// FewUnownedTilesNear lets that pass (0x56ceab..0x56cee2, 0x56d2e6..0x56d315;
// FewUnownedTilesNear always says 1, a bug kept in its replacement).
bool BlockedByOtherOwner(std::uint16_t owner, std::uint16_t x, std::uint16_t y) {
    if (owner == kNoOwner || owner == g_aiPlayerNumber) {
        return false;
    }
    return AskTile(S3RE_CALL(kFewUnownedTilesNear, AI_FewUnownedTilesNear), x, y) != 0;
}

// The candidate position: another area, the same walk region, and
// (step 2 only) not another player's tile; then the foreign cell check.
// 0x56ce61..0x56cf03 (every direction) and 0x56cf6e..0x56cfc1 (random).
bool IsExpansionSite(const WrappedPos& pos, std::uint16_t direction, std::uint16_t area, std::uint8_t region,
                     bool checkOwner) {
    const std::uint16_t areaThere = AreaInDirection(pos, direction);
    if (areaThere == kNone || areaThere == area) {
        return false;
    }
    const auto x = static_cast<std::uint16_t>(pos.x);
    const auto y = static_cast<std::uint16_t>(pos.y);
    // The original passes (x | y << 16, y | width << 16); the callee reads words.
    if (static_cast<std::uint16_t>(WalkRegionAlongRow(x, y)) != region) {
        return false;
    }
    if (checkOwner) {
        const auto owner = static_cast<std::uint16_t>(AskTile(S3RE_CALL(kTileOwner, AI_TileOwner), x, y));
        if (BlockedByOtherOwner(owner, x, y)) {
            return false;
        }
    }
    return AskTile(S3RE_CALL(kHasForeignCellAround, AI_HasForeignCellAround), x, y) != 0;
}

// What the resource search looks for (0x56cfc7..0x56d19d): the kinds of
// sites the area has none of.
struct WantedResources {
    bool trees = false, stones = false, water = false, fish = false, farmland = false;
    bool rice = false, sulfur = false, gems = false, vineyard = false;
    std::uint32_t options = 1;  // building at once, plus one per missing kind
};

void Ask(bool missing, const GameText& question, WantedResources& wanted, bool* flag) {
    if (!missing) {
        return;
    }
    ++wanted.options;
    if (flag != nullptr) {
        *flag = true;
    }
    GameDebugLog(question);
}

WantedResources FindMissingSites(const AiAreaNode* data, std::uint16_t race) {
    WantedResources wanted;
    Ask(SiteCount(data, kTreeSites) == 0, texts::kExpandTreesQ, wanted, &wanted.trees);
    Ask(SiteCount(data, kStoneSites) == 0, texts::kExpandStonesQ, wanted, &wanted.stones);
    Ask(SiteCount(data, kIronSites) == 0, texts::kExpandIronQ, wanted, nullptr);
    Ask(SiteCount(data, kCoalSites) == 0, texts::kExpandCoalQ, wanted, nullptr);
    Ask(SiteCount(data, kGoldSites) == 0, texts::kExpandGoldQ, wanted, nullptr);
    Ask(SiteCount(data, kFishSites) == 0, texts::kExpandFishQ, wanted, &wanted.fish);
    Ask(SiteCount(data, kWaterSites) == 0, texts::kExpandWaterQ, wanted, &wanted.water);
    Ask(SiteCount(data, kFarmlandSites) == 0, texts::kExpandFarmlandQ, wanted, &wanted.farmland);
    switch (race) {
    case Value(Race::Roman): Ask(SiteCount(data, kVineyardSites) == 0, texts::kExpandVineyardQ, wanted, &wanted.vineyard); break;
    case Value(Race::Egyptian): Ask(SiteCount(data, kGemSites) == 0, texts::kExpandGemsQ, wanted, &wanted.gems); break;
    case Value(Race::Asian):
        Ask(SiteCount(data, kRiceSites) == 0, texts::kExpandSwampQ, wanted, &wanted.rice);
        Ask(SiteCount(data, kSulfurSites) == 0, texts::kExpandSulfurQ, wanted, &wanted.sulfur);
        break;
    default: break;
    }
    return wanted;
}

// The resource the cell offers, as the original tests them (0x56d328..0x56d40c);
// nullptr = none of the wanted ones.
const GameText* ResourceFound(const AiGridCell& cell, const WantedResources& wanted, std::uint16_t race) {
    if (wanted.trees) {
        return cell.trees_around > kManyTrees ? &texts::kExpandTreesFound : nullptr;
    }
    if (wanted.stones) {
        return cell.stones_around > kManyStones ? &texts::kExpandStonesFound : nullptr;
    }
    if (wanted.water && cell.stream_tiles != 0) {
        return &texts::kExpandWaterFound;
    }
    if (wanted.fish && cell.resources_around[kGridFish] > kSomeResource) {
        return &texts::kExpandFishFound;
    }
    if (race == Value(Race::Asian)) {
        if (wanted.rice && cell.rice_land_around > kSomeLand) {
            return &texts::kExpandSwampFound;
        }
        if (wanted.sulfur && cell.resources_around[kGridSulfur] > kSomeResource) {
            return &texts::kExpandSulfurFound;
        }
    } else if (race == Value(Race::Egyptian)) {
        if (wanted.gems && cell.resources_around[kGridGems] > kSomeResource) {
            return &texts::kExpandGemsFound;
        }
    } else if (race == Value(Race::Roman)) {
        if (wanted.vineyard && cell.wine_land_around > kSomeLand) {
            return &texts::kExpandVineyardFound;
        }
    }
    if (cell.resources_around[kGridCoal] > kSomeResource) {
        return &texts::kExpandCoalFound;
    }
    if (cell.resources_around[kGridIron] > kSomeResource) {
        return &texts::kExpandIronFound;
    }
    if (cell.resources_around[kGridGold] > kSomeResource) {
        return &texts::kExpandGoldFound;
    }
    if (wanted.farmland && cell.grain_land_around > kMuchFarmland) {
        return &texts::kExpandFarmlandFound;
    }
    return nullptr;
}

// Signed division by 8 rounding toward zero (cdq / and 7 / add / sar 3).
std::int32_t CellOf(std::int16_t tile) { return tile / (1 << kTilesPerCellShift); }

// 0x56d1cc..0x56d466: looks for a grid cell around the position with a
// wanted resource. Returns true when one is found (logged).
bool FindResourceCell(const WrappedPos& pos, const WantedResources& wanted, std::uint16_t race, std::uint16_t area,
                      std::uint8_t region) {
    GameDebugLog(texts::kExpandResources);
    const std::int32_t cellX0 = CellOf(pos.x);
    const std::int32_t cellY0 = CellOf(pos.y);
    // The radius word; the loops count in dwords and compare their low
    // words, signed, with it (0x56d1f1..0x56d44f).
    const auto radius = static_cast<std::int16_t>(g_aiPlayerSetup.get()->expand_search_radius);
    const std::int32_t start = -static_cast<std::int32_t>(static_cast<std::uint16_t>(radius));
    auto* land = g_aiLandEvaluation.get();
    for (std::int32_t j = start; static_cast<std::int16_t>(j) <= radius; ++j) {
        for (std::int32_t i = start; static_cast<std::int16_t>(i) <= radius; ++i) {
            const std::int32_t cellX = cellX0 + i;
            const std::int32_t cellY = cellY0 + j;
            const auto cx = static_cast<std::int16_t>(cellX);
            const auto cy = static_cast<std::int16_t>(cellY);
            if (cx < 0 || static_cast<std::uint32_t>(cx) >= land->width || cy < 0 ||
                static_cast<std::uint32_t>(cy) >= land->height) {
                continue;
            }
            const std::uint32_t tileX = static_cast<std::uint32_t>(cellX) * 8 + kCellCentre;
            const std::uint32_t tileY = static_cast<std::uint32_t>(cellY) * 8 + kCellCentre;
            if (static_cast<std::uint16_t>(ai::AreaAlongRow(tileX, tileY)) == area) {
                continue;
            }
            if (static_cast<std::uint16_t>(WalkRegionAlongRow(tileX, tileY)) != region) {
                continue;
            }
            const auto owner = static_cast<std::uint16_t>(
                S3RE_CALL(kCellCentreOwner, AI_CellCentreOwner)(g_aiLandEvaluation, nullptr, static_cast<std::uint32_t>(cx), static_cast<std::uint32_t>(cy)));
            if (BlockedByOtherOwner(owner, static_cast<std::uint16_t>(tileX), static_cast<std::uint16_t>(tileY))) {
                continue;
            }
            const AiGridCell* cell = land->GridCell(static_cast<std::uint32_t>(cx),
                                                                         static_cast<std::uint32_t>(cy));
            if (const GameText* found = ResourceFound(*cell, wanted, race)) {
                GameDebugLog(*found);
                return true;
            }
        }
    }
    GameDebugLog(texts::kExpandNothingFound, static_cast<std::uint32_t>(area));
    return false;
}

// 0x56d4db..0x56d567: orders a small tower at the position unless one is
// already ordered near it.
void OrderSmallTower(const WrappedPos& pos) {
    const auto x = static_cast<std::uint16_t>(pos.x);
    const auto y = static_cast<std::uint16_t>(pos.y);
    if (S3RE_CALL(kHasSiteNoteNear, AI_HasSiteNoteNear)(Value(BuildingType::SmallTower), x, y, kTowerNoteDistance) != 0) {
        return;
    }
    auto* const note = new DoBuildHouseNote(Value(BuildingType::SmallTower), x, y, kTowerNoteValue);
    if (note == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kNotePtr.c_str(), texts::kCompGExpandSourceFile.c_str(),
                                                     kNoteLine);
    }
    g_aiPlayer.get()->AddNote(note, kRootNote, kNoRequester);
}

}  // namespace

void __fastcall GLOBAL_EXPAND_EMPIRE_AGENT_Run(ExpandEmpireAgent* self, void* edx);
void __fastcall GLOBAL_EXPAND_EMPIRE_AGENT_MakeBuildOrders(ExpandEmpireAgent* self, void* edx, std::uint32_t x,
                                                                    std::uint32_t y, std::uint32_t radius);

using ExpandRunFn = decltype(&GLOBAL_EXPAND_EMPIRE_AGENT_Run);
S3RE_HOOK(0x0056cd20, GLOBAL_EXPAND_EMPIRE_AGENT_Run, ExpandRunFn, Original_GLOBAL_EXPAND_EMPIRE_AGENT_Run,
          GLOBAL_EXPAND_EMPIRE_AGENT_Run);
using ExpandOrdersFn = decltype(&GLOBAL_EXPAND_EMPIRE_AGENT_MakeBuildOrders);
S3RE_HOOK(0x0056cd90, GLOBAL_EXPAND_EMPIRE_AGENT_MakeBuildOrders, ExpandOrdersFn,
          Original_GLOBAL_EXPAND_EMPIRE_AGENT_MakeBuildOrders, GLOBAL_EXPAND_EMPIRE_AGENT_MakeBuildOrders);

void ExpandEmpireAgent::Run() {
    AiAreaNode* data = g_aiPlayerData;
    AiCandidate& tower = data->value.best[kOrderedCandidates + Value(BuildingType::SmallTower)];
    if (tower.score == 0) {
        return;
    }
    tower.score = 0;
    const std::uint32_t id =
        S3RE_CALL(kNextGarrisonedMilitaryBuilding, AI_NextGarrisonedMilitaryBuilding)(military_cursor, g_aiPlayerNumber);
    military_cursor = id;
    if (id == kNone) {
        return;
    }
    using BuildingFn = const layout::Building*(__fastcall*)(std::uint32_t id);
    const layout::Building* building = S3RE_CALL(kBuildingIfUsed, AI_BuildingIfUsed_58e1c0)(id);
    const std::uint16_t type = Value(building->art);
    const std::uint32_t radius = S3RE_CALL(kTerritoryRadius, AI_TerritoryRadius)(&type);
    S3RE_CALL(kMakeBuildOrders, GLOBAL_EXPAND_EMPIRE_AGENT_MakeBuildOrders)(this, nullptr, building->x, building->y,
                                                                            radius);
}

// Purpose: When the computer player has taken a small tower for building,
// the expand agent picks its next garrisoned military building and looks
// for a place to expand beyond that building's territory.
void __fastcall GLOBAL_EXPAND_EMPIRE_AGENT_Run(ExpandEmpireAgent* self, void* /*edx*/) {
    self->ExpandEmpireAgent::Run();
}

// Purpose: The expand agent's decision where to put a small tower beyond a
// military building's territory: in a direction where the land is another
// area of the same walkable region next to foreign land, after a long time
// without expanding in any such direction, otherwise in a random one, and
// then (randomly) only when a resource the player lacks sites for is near.
void __fastcall GLOBAL_EXPAND_EMPIRE_AGENT_MakeBuildOrders(ExpandEmpireAgent* /*self*/, void* /*edx*/,
                                                                    std::uint32_t x, std::uint32_t y,
                                                                    std::uint32_t radius) {
    const auto area = static_cast<std::uint16_t>(ai::AreaAlongRow(x, y));
    if (area == kNone) {
        return;
    }
    const auto region = static_cast<std::uint8_t>(WalkRegionAlongRow(x, y));
    WrappedPos pos;  // (the constructor sets every field)
    pos.ConstructXywh(x, y, g_aiMapSizeX, g_aiMapSizeY);
    const std::uint32_t steps = radius + kExtraSteps;
    GameDebugLog(texts::kExpandStart);
    AiAreaNode* data = g_aiPlayerData;
    if (data->value.steps_since_expansion > kLongNotExpanded) {
        // 0x56ce1c..0x56cf19: every direction from the building.
        for (std::uint32_t direction = 0; direction < kDirections; ++direction) {
            pos.SetPosition(x, y);
            if (Advance(&pos, direction, steps) != 0 && IsExpansionSite(pos, kNoStepping, area, region, true)) {
                GameDebugLog(texts::kExpandLongNotExpanded);
                OrderSmallTower(pos);
                return;
            }
        }
        return;
    }
    // 0x56cf1e..0x56d1c8: one random direction.
    const auto direction = static_cast<std::uint16_t>((Random() & 0xffff) % kDirections);
    if (Advance(&pos, direction, steps) == 0 || !IsExpansionSite(pos, direction, area, region, false)) {
        return;
    }
    const auto race = static_cast<std::uint16_t>(g_aiWorld.get()->players[g_aiPlayerNumber].race);
    const WantedResources wanted = FindMissingSites(data, race);
    const auto choice = static_cast<std::uint16_t>((Random() & 0xffff) % wanted.options);
    if (choice == 0 && !wanted.trees && !wanted.stones) {
        OrderSmallTower(pos);
        return;
    }
    if (!FindResourceCell(pos, wanted, race, area, region)) {
        return;
    }
    OrderSmallTower(pos);
}

}  // namespace s3re::game

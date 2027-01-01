#pragma once

// What the job handlers of CGameData::UpdateSettlers (update_settlers.cpp) share. They live in the settler_jobs_*.cpp
// files, grouped by profession:
//
// settler_jobs_units.cpp     new, idle, soldiers, walking, work start
// settler_jobs_building.cpp  diggers, builders, carriers, wood, stone, forester
// settler_jobs_metal.cpp     sawmill, smelters, miners, smiths, war machines
// settler_jobs_food.cpp      weapon smith, pig farm, butcher, farmer, miller, baker, fisher, waterworker
// settler_jobs_drinks.cpp    pioneer land, rice farmer, winegrower, distillers, brewer, powder maker, charcoal burner
// settler_jobs_special.cpp   shipyard, ships, healer, thief, geologist, beekeeper, mead maker, alchemist, gongs
//
// The loop dispatches each settler to the file that holds its job's handler (kJobFamily); each file switches on the job.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/job_ids.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/typed_fields.h"
#include "game/world.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t Pathing_FindPath(CGameData* world, std::uint32_t number);  // pathing/pathing.cpp
std::uint32_t DirectionFromDelta(std::int32_t dx, std::int32_t dy);      // map/map_directions.cpp
std::uint32_t NextDirection(std::uint32_t direction);                    // map/map_directions.cpp
std::uint32_t PreviousDirection(std::uint32_t direction);                // map/map_directions.cpp

}  // namespace s3re::game

namespace s3re::game::settler_jobs {

using layout::Area;
using layout::Building;
using layout::Pile;
using layout::Player;
using layout::Settler;
using layout::Tile;
using Job = SettlerJob;

// What the loop does after a handler.
enum class JobResult {
    Next,   // on to the next settler
    Again,  // run the same settler again this step
};

// Scratch values that keep what one settler's handler left for the next one's, in the same call of UpdateSettlers. In the
// original they share the loop's variables; only those that some handler reads before writing them are kept here. A
// handler that writes one of them updates it here. They start at 0.
struct FrameSlots {
    std::uint32_t slot14 = 0;
    std::uint32_t slot20 = 0;
    std::uint32_t slot30 = 0;
    std::uint32_t slot44 = 0;
    std::uint32_t slot58 = 0;
    std::uint32_t slot5c = 0;
};

// One settler's turn.
struct SettlerContext {
    CGameData* world;
    std::uint32_t number;
    Settler& settler;
    std::uint32_t job;       // the job the dispatch used
    std::uint32_t type;      // the settler type read at the loop head
    std::int32_t typeClass;
    FrameSlots& frame;
};

// The job handler families (update_settlers.cpp dispatches by kJobFamily).
JobResult RunUnitJobs(SettlerContext& ctx);      // settler_jobs_units.cpp
JobResult RunBuildingJobs(SettlerContext& ctx);  // settler_jobs_building.cpp
JobResult RunMetalJobs(SettlerContext& ctx);     // settler_jobs_metal.cpp
JobResult RunFoodJobs(SettlerContext& ctx);      // settler_jobs_food.cpp
JobResult RunDrinkJobs(SettlerContext& ctx);     // settler_jobs_drinks.cpp
JobResult RunSpecialJobs(SettlerContext& ctx);   // settler_jobs_special.cpp

constexpr std::uintptr_t kBuildingDone = 0x004dbc50;          // (building)
constexpr std::uintptr_t kPileIncAmountLeaving = 0x005058c0;  // (pile)
constexpr std::uintptr_t kCreateSettler = 0x0050c9e0;         // 4 args -> settler
constexpr std::uintptr_t kCreateSevenTileUnit = 0x0050dd20;   // 4 args
constexpr std::uintptr_t kRecalculateTerritory = 0x00519a90;  // 2 args

// Record access by number (not range-checked).
inline Settler& SettlerAt(CGameData* world, std::uint32_t n) { return *(world->settlers + n); }
inline Building& BuildingAt(CGameData* world, std::uint32_t n) { return *(world->buildings + n); }
inline Pile& PileAt(CGameData* world, std::uint32_t n) { return *(world->piles + n); }
inline Player& PlayerAt(CGameData* world, std::uint32_t n) { return *(world->players + n); }
inline Area& AreaAt(CGameData* world, std::uint32_t n) { return *(world->areas + n); }
inline Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

}  // namespace s3re::game::settler_jobs

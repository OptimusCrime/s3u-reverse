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
#include "game/records.h"
#include "game/world.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t DirectionFromDelta(std::int32_t dx, std::int32_t dy);  // map/map_directions.cpp
std::uint32_t NextDirection(std::uint32_t direction);                // map/map_directions.cpp
std::uint32_t PreviousDirection(std::uint32_t direction);            // map/map_directions.cpp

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

// One settler's turn.
struct SettlerContext {
    CGameData* world;
    std::uint32_t number;
    Settler& settler;
    // As they were when its turn began (a handler changes them).
    Job job;
    SettlerType type;
    SettlerClass typeClass;
    // The pile that a settler of this step last took from, put on or looked at. In the original it shares a variable of the
    // loop, so it may still be an earlier settler's (ShipLoadAtHarbour).
    std::uint32_t& lastPile;

    Tile& OwnTile() const;        // where it stands
    Building& Workplace() const;  // Settler::building
    void Animate(std::uint32_t animation) const { world->SetSettlerAnimation(number, animation); }
    void SetTarget(std::uint32_t x, std::uint32_t y) const { world->SetSettlerTarget(number, x, y); }
};

// The job handler families (update_settlers.cpp dispatches by kJobFamily).
JobResult RunUnitJobs(SettlerContext& ctx);      // settler_jobs_units.cpp
JobResult RunBuildingJobs(SettlerContext& ctx);  // settler_jobs_building.cpp
JobResult RunMetalJobs(SettlerContext& ctx);     // settler_jobs_metal.cpp
JobResult RunFoodJobs(SettlerContext& ctx);      // settler_jobs_food.cpp
JobResult RunDrinkJobs(SettlerContext& ctx);     // settler_jobs_drinks.cpp
JobResult RunSpecialJobs(SettlerContext& ctx);   // settler_jobs_special.cpp

// The tile dx, dy steps from a tile offset.
inline Tile& TileNear(CGameData* world, std::uint32_t offset, std::int32_t dx, std::int32_t dy) {
    return TileAtOffset(
        world, offset + static_cast<std::uint32_t>(dx) * kTileRowBytes + static_cast<std::uint32_t>(dy) * kTileBytes);
}
inline Tile& SettlerContext::OwnTile() const { return TileAt(world, settler.x, settler.y); }
inline Building& SettlerContext::Workplace() const { return BuildingAt(world, settler.building); }

// ------------------------------------------------------------- steps that many professions share

constexpr std::uint8_t kPileFull = 7;     // a pile with more units takes no more
constexpr std::uint16_t kWaitTicks = 10;  // nothing to do: how long until the next look
constexpr std::uint8_t kRequestWork = 1;  // Building::request_flags: the building may work

// 0x4f8b7c: looks again in ten ticks.
inline JobResult WaitTen(SettlerContext& ctx) {
    ctx.settler.counter = kWaitTicks;
    return JobResult::Next;
}

// The next job and its animation.
inline JobResult NextStep(SettlerContext& ctx, Job next, std::uint32_t animation) {
    ctx.settler.job = next;
    ctx.Animate(animation);
    return JobResult::Next;
}

// 0x4f8f44, 0x4ecf12: a worker comes to its workplace for the first time: counted there, and off its tile.
inline JobResult StartAtWorkplace(SettlerContext& ctx, Job first) {
    ctx.settler.job = first;
    ++ctx.Workplace().production.worker_inside;
    ctx.OwnTile().settler = 0;
    ctx.settler.counter = 0;
    return JobResult::Next;
}

// 0x4ece3b: the same for a worker that searches: from the work point on.
inline JobResult StartSearching(SettlerContext& ctx, Job first) {
    ctx.settler.next = 0;
    return StartAtWorkplace(ctx, first);
}

// Off its tile, and on with the next job.
inline JobResult LeaveTile(SettlerContext& ctx, Job next) {
    ctx.settler.job = next;
    ctx.OwnTile().settler = 0;
    ctx.settler.counter = 0;
    return JobResult::Next;
}

// 0x4f73bb: the same, and the next job's turn comes at once.
inline JobResult LeaveTileAgain(SettlerContext& ctx, Job next) {
    LeaveTile(ctx, next);
    return JobResult::Again;
}

// Out of the door, and off on the walk `walk` to the target set before.
inline JobResult WalkOut(SettlerContext& ctx, Job walk) {
    ctx.world->MoveSettlerToDoor(ctx.number);
    ctx.settler.counter = 0;
    ctx.settler.job = walk;
    return JobResult::Again;
}

// 0x4f4328: walks to the building's door.
inline JobResult WalkToDoor(SettlerContext& ctx) {
    ctx.settler.counter = 0;
    const Building& building = ctx.Workplace();
    ctx.SetTarget(building.door_x, building.door_y);
    return JobResult::Next;
}
inline JobResult WalkHome(SettlerContext& ctx, Job job) {
    ctx.settler.job = job;
    return WalkToDoor(ctx);
}
// 0x4f827f: the same, with the first step at once.
inline JobResult WalkHomeAgain(SettlerContext& ctx, Job job) {
    WalkHome(ctx, job);
    return JobResult::Again;
}

// 0x4f221a, 0x4f2eda, 0x4f3294: into the building.
inline JobResult GoIn(SettlerContext& ctx, Job job, std::uint32_t animation) {
    ctx.world->MoveSettlerIntoBuilding(ctx.number);
    return NextStep(ctx, job, animation);
}

// Back at the door: puts down what it carries, or goes in without.
inline JobResult ComeHome(SettlerContext& ctx, Job deliver, std::uint32_t deliverAnimation, Job goIn,
                          std::uint32_t goInAnimation) {
    if (ctx.settler.slot != 0) {
        return NextStep(ctx, deliver, deliverAnimation);
    }
    return GoIn(ctx, goIn, goInAnimation);
}

inline bool WantsWork(const SettlerContext& ctx) { return (ctx.Workplace().request_flags & kRequestWork) != 0; }
// Whether goods lie in input pile `slot` (1 the first, as the original counts them here).
inline bool HasInput(const SettlerContext& ctx, std::uint32_t slot) {
    return ctx.world->BuildingPileHasGoods(ctx.settler.building, slot);
}
inline bool OutputHasRoom(const SettlerContext& ctx) {
    return PileAt(ctx.world, ctx.Workplace().pile_ring).amount <= kPileFull;
}
// One unit of input pile `index` (0 the first) is promised to this worker.
inline void ReserveInput(const SettlerContext& ctx, std::uint32_t index) {
    ctx.world->PileIncAmountLeaving(ctx.Workplace().piles[index]);
}
// Takes one unit from input pile `index`, off the player's goods.
inline void TakeInput(const SettlerContext& ctx, std::uint32_t index, Good good) {
    ctx.world->TakeGoodFromPile(ctx.Workplace().piles[index]);
    ctx.world->SubtractPlayerCounter(ctx.settler.owner, Value(good), 1);
}
// The same for the pile's own good, read after the unit was taken.
inline void TakeInput(const SettlerContext& ctx, std::uint32_t index) {
    ctx.world->TakeGoodFromPile(ctx.Workplace().piles[index]);
    const Good good = PileAt(ctx.world, ctx.Workplace().piles[index]).good;
    ctx.world->SubtractPlayerCounter(ctx.settler.owner, Value(good), 1);
}
// Counts a produced unit: the statistics and the player's goods.
inline void CountProduct(const SettlerContext& ctx, std::uint32_t good) {
    ctx.world->AddStatistic(ctx.settler.owner, good, 1);
    ctx.world->AddPlayerCounter(ctx.settler.owner, good, 1);
}
// Puts one unit on the output pile.
inline void StoreProduct(const SettlerContext& ctx, Good good) {
    ctx.world->PileIncAmountComing(ctx.Workplace().pile_ring);
    ctx.world->AddGoodsToPile(ctx.Workplace().pile_ring);
    CountProduct(ctx, Value(good));
}

// Puts one unit of the first input that lies there and is still wanted into what the building makes to order (war machine,
// ammunition, gong), then `next`; `third`: the kind of the third input.
JobResult PutOrderedInput(SettlerContext& ctx, Good third, Job next);  // settler_jobs_metal.cpp

// ------------------------------------------------------------- the search around a building's work point

// A search looks at some entries of CGameData::offsets per turn; Settler::next is where the next one starts.
inline TilePosition SearchPlace(const SettlerContext& ctx, std::uint32_t tries) {
    const Building& building = ctx.Workplace();
    return TileAround(ctx.world, building.work_x, building.work_y, ctx.settler.next + tries);
}

// The next search starts after the entries tried (at least one further), from `end` on at the work point again.
inline void AdvanceSearch(SettlerContext& ctx, std::uint32_t tried, std::uint16_t end) {
    Settler& settler = ctx.settler;
    settler.next = static_cast<std::uint16_t>(settler.next + (tried == 0 ? 1 : tried));
    if (settler.next >= end) {
        settler.next = 0;
    }
}

// Before leaving for (x, y): the worker appears on its tile.
inline void SetOutFor(const SettlerContext& ctx, std::uint32_t x, std::uint32_t y) {
    ctx.OwnTile().settler = static_cast<std::uint16_t>(ctx.number);
    ctx.SetTarget(x, y);
}

}  // namespace s3re::game::settler_jobs

// Walking settlers (UpdateSettlers' walking jobs) and the job lists the
// pathfinder uses.
//
// CGameData::AddTileTraffic (0x00503940): (x, y): unless the tile's traffic
//   byte (+0x12) is 255 it is increased by one; when it reaches 12 or more,
//   CGameData::WearPath (0x51b7f0) is called for the tile (which adds 9 when
//   the tile becomes a path). thiscall, ret 8. EAX = the address of the
//   traffic byte, or WearPath's EAX when it was called (the only caller,
//   WalkSettler 0x500860, ignores it).
// CGameData::IsWalkingJob (0x004fa6d0): (job) -> AL = 1 for the 47 jobs that
//   UpdateSettlers hands to WalkSettler (handler 0x4ead27 and the two jobs
//   UnitWalk and UnitWalkCountdown that call it too), else 0. The upper 24 bits of EAX
//   are those of the argument. ret 4, ECX unused. Called by 0x4a33d0.
// CGameData::IsStationaryJob (0x004fa880, was Logic_sub_4fa880, proposed
//   "IsWalkingOrIdleJob"): (job) -> AL = 0 for the same 47 walking jobs and
//   the idle jobs Nothing and UnitIdle, AL = 1 for every other job (the
//   settler is working at a place). Upper EAX bits as above. ret 4, ECX
//   unused. Called by Pathing::TileCost (0x4a36a0): a tile whose settler is
//   busy counts as blocked.
// CGameData::WalkSettler (0x00500860, was Logic_sub_500860): (settler) ->
//   EAX = 1 when UpdateSettlers should handle the settler again at once
//   (it stores EAX at 0x4ead2f), else 0. thiscall, ret 4. One step of a
//   walking settler (the 47 walking jobs):
//   1. animation frame +0x16 = (+0x16 + +0x19) % (catapult ? 36 : 12).
//   2. Not at the target (+0x24/+0x26), and not within path_cache[5]
//      steps of (path_cache[2], [3]) when path_cache[4] is kNearMark: a
//      step (WalkStep). A target off the map logs "Settler tries to reach
//      spot out of map". The catapult stands on seven tiles (part settlers
//      chained through +0x20): WalkSevenTileUnit. Ferries, and trade ships
//      unless +0x3c is 255: WalkShip. Everyone else: WalkOne.
//   3. At the target: +0x16 = 0 and the job's next step (Arrive): most jobs
//      become the next job; some step onto their building's tile A with an
//      animation; WalkToOwnArea, the ships' waypoint legs and the
//      UnitWalk / UnitWalkCountdown walk states have their own handlers below.
//   Known difference: Amazon soldiers that shoot at a catapult or ship
//   with a delay roll above 20000 take the delay from the building last
//   looked at in the target search (+0x38 + 1); when no building was
//   looked at, the original reads an uninitialized local; ours uses
//   building 0.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/races.h"
#include "game/enums/settler_types.h"
#include "game/enums/buildings.h"
#include "game/enums/job_ids.h"
#include "game/enums/terrain.h"
#include "game/enums/directions.h"
#include "game/globals.h"
#include "game/pathing/pathing.h"
#include "game/raw.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/typed_fields.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// settlers/settler_records.cpp
// settlers/settler_records.cpp
// buildings/building_tiles.cpp
// settlers/settler_idle.cpp
// map/map.cpp
// map/map.cpp
std::uint32_t __stdcall DirectionFromDelta(std::int32_t dx, std::int32_t dy);  // map/map_directions.cpp
// environment/map_effect_spawns.cpp
// environment/map_effects.cpp
std::uint32_t __fastcall Pathing_FindPath(CGameData* world, void*, std::uint32_t number);  // pathing/pathing.cpp

namespace {

using layout::Tile;
using Job = SettlerJob;

// UpdateSettlers' walking jobs (IsWalkingJob's list, 0x4fa6d0).
constexpr Job kWalkingJobs[] = {Job::StepAside,
                                Job::WalkToWork,
                                Job::DiggerWalkToSpot,
                                Job::CarrierWalkToPile,
                                Job::CarrierWalkToBuilding,
                                Job::BuilderWalkToWait,
                                Job::BuilderWalkToSpot,
                                Job::WoodcutterWalkToTree,
                                Job::StonecutterWalkToStone,
                                Job::WoodcutterWalkHome,
                                Job::StonecutterWalkHome,
                                Job::ForesterWalkToSpot,
                                Job::ForesterWalkHome,
                                Job::UnitWalk,
                                Job::CarrierWalkToSourcePile,
                                Job::CarrierWalkToTargetPile,
                                Job::CarrierWalkToTool,
                                Job::FarmerWalkToSow,
                                Job::FarmerWalkHome,
                                Job::FarmerWalkHomeLoaded,
                                Job::FarmerWalkToHarvest,
                                Job::WalkToOwnArea,
                                Job::UnitWalkCountdown,
                                Job::FisherWalkToWater,
                                Job::FisherWalkHome,
                                Job::WaterworkerWalkToWater,
                                Job::WaterworkerWalkHome,
                                Job::RiceFarmerWalkToPlant,
                                Job::RiceFarmerWalkHome,
                                Job::RiceFarmerWalkHomeLoaded,
                                Job::RiceFarmerWalkToHarvest,
                                Job::WinegrowerWalkToPlant,
                                Job::WinegrowerWalkHome,
                                Job::WinegrowerWalkHomeLoaded,
                                Job::WinegrowerWalkToHarvest,
                                Job::DonkeyWalkToPile,
                                Job::DonkeyWalkToMarket,
                                Job::ShipyardWalkToSlipway,
                                Job::ShipyardWalkHome,
                                Job::ShipWalkToHarbour,
                                Job::ShipSailWithCargo,
                                Job::ShipSailHome,
                                Job::DonkeyWalkHome,
                                Job::BeekeeperWalkToHiveSpot,
                                Job::BeekeeperWalkHome,
                                Job::BeekeeperWalkToHive,
                                Job::BeekeeperWalkHomeLoaded};
static_assert(sizeof(kWalkingJobs) / sizeof(kWalkingJobs[0]) == 47);

// The callers pass the job as a dword and the original compares all 32 bits.
bool InWalkingList(std::uint32_t job) {
    for (const Job walking : kWalkingJobs) {
        if (job == Value(walking)) {
            return true;
        }
    }
    return false;
}

// The upper 24 bits of EAX are the argument's (the original sets only AL).
std::uint32_t WithFlagInAl(std::uint32_t job, bool flag) {
    return (job & 0xffffff00u) | (flag ? 1u : 0u);
}

constexpr std::uint8_t kTrafficSaturated = 255;
constexpr std::uint8_t kTrafficMakesPath = 12;

}  // namespace

using TileFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x, std::uint32_t y);
using JobFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t job);

// Purpose: Counts a settler's step onto a tile; tiles walked on often enough become paths.
void __fastcall CGameData_AddTileTraffic(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAtOffset(world, TileOffset(x, y));
    if (tile.traffic == kTrafficSaturated) {
        return;
    }
    ++tile.traffic;
    if (tile.traffic < kTrafficMakesPath) {
        return;
    }
    CGameData_WearPath(world, nullptr, x, y);
}

// Purpose: Whether a job is one of the walking jobs (the settler is on its way somewhere).
std::uint32_t __fastcall CGameData_IsWalkingJob(CGameData*, void*, std::uint32_t job) {
    return WithFlagInAl(job, InWalkingList(job));
}

// Purpose: Whether a settler with this job stays where it is (it is neither walking nor idle), so
// the pathfinder treats its tile as blocked.
std::uint32_t __fastcall CGameData_IsStationaryJob(CGameData*, void*, std::uint32_t job) {
    const bool moving = InWalkingList(job) || job == Value(Job::Nothing) || job == Value(Job::UnitIdle);
    return WithFlagInAl(job, !moving);
}

S3RE_HOOK(0x00503940, CGameData_AddTileTraffic, decltype(&CGameData_AddTileTraffic), Original_CGameData_AddTileTraffic,
          CGameData_AddTileTraffic);
S3RE_HOOK(0x004fa6d0, CGameData_IsWalkingJob, decltype(&CGameData_IsWalkingJob), Original_CGameData_IsWalkingJob, CGameData_IsWalkingJob);
S3RE_HOOK(0x004fa880, CGameData_IsStationaryJob, decltype(&CGameData_IsStationaryJob), Original_CGameData_IsStationaryJob,
          CGameData_IsStationaryJob);

// ---------------------------------------------------------------------------
// WalkSettler
// ---------------------------------------------------------------------------

namespace {

using layout::Settler;

// Callees, called through their S3.EXE addresses (Detours sends the calls
// to our replacements in the game; tests and emulator specs replace some).
constexpr std::uintptr_t kFindPath = 0x004a1ee0;
constexpr std::uintptr_t kAddTimer = 0x004fefd0;
constexpr std::uintptr_t kTileDistance = 0x004ff320;
constexpr std::uintptr_t kNeighbourX = 0x00503700;
constexpr std::uintptr_t kNeighbourY = 0x00503730;
constexpr std::uintptr_t kDirectionFromDelta = 0x005037f0;
constexpr std::uintptr_t kResetSettlerToIdle = 0x0050cf50;
constexpr std::uintptr_t kMoveSettlerToBuildingTileA = 0x0050de90;
constexpr std::uintptr_t kRemoveSettlerFromLists = 0x0050dff0;
constexpr std::uintptr_t kSetSettlerAnimation = 0x0050e2c0;
constexpr std::uintptr_t kSpawnDeathEffect = 0x00544e70;  // MapEffects::Spawn_544e70
constexpr std::uintptr_t kSpawnProjectile = 0x00545b90;   // MapEffects::SpawnProjectile

// TileDistance (stdcall) called as a thiscall on the world, as the original
// does (the world in ECX is unused): S3RE_CALL_AS with this type.
using TileDistanceThisFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x0, std::uint32_t y0,
                                                      std::uint32_t x1, std::uint32_t y1);

std::uint32_t NeighbourXOf(std::uint32_t x, std::uint32_t direction) {
    return S3RE_CALL(kNeighbourX, NeighbourX)(x, direction);
}
std::uint32_t NeighbourYOf(std::uint32_t y, std::uint32_t direction) {
    return S3RE_CALL(kNeighbourY, NeighbourY)(y, direction);
}

// Settler::path_cache: up to three waypoints (x, y); [4] can instead mark
// how the walk ends.
constexpr std::uint16_t kNoWaypoint = 0xffff;
constexpr std::uint16_t kPatrolMark = 0xfffe;   // path_cache[4]: swap the two waypoints
constexpr std::uint16_t kNearMark = 0xfffd;     // path_cache[4]: (pc[2], pc[3]) within pc[5] steps is enough

constexpr std::uint8_t kShipWalksLikeSettler = 0xff;  // Settler::ship_walk of a trade ship on a route
constexpr std::uint8_t kShipWalkDirection = 0x07;     // its low three bits: the last direction
constexpr std::uint8_t kShipWalkCountStep = 0x08;     // the rest: disagreeing path searches
constexpr std::uint8_t kShipWalkGiveUp = 0xf8;        // 31 disagreements

constexpr std::uint32_t kWalkFrames = 12;           // Settler::frame cycles through 12 frames ...
constexpr std::uint32_t kCatapultWalkFrames = 36;   // ... the catapult's through 36
constexpr std::uint16_t kShipWaitTicks = 7;

// Settler::walk_state (+0x1a) of the jobs UnitWalk / UnitWalkCountdown at their target.
constexpr std::uint8_t kWalkStateBoardShip = 1;     // land units: board a ferry
constexpr std::uint8_t kWalkStateShoot = 2;         // soldiers at their post
constexpr std::uint8_t kWalkStateThiefArrived = 3;  // probably: the thief is at the enemy's piles
constexpr std::uint8_t kWalkStateThiefStole = 4;    // probably: going back with the stolen good
constexpr std::uint8_t kWalkStateThiefBack = 5;

// Tile flags used here beyond layout.h's (re/structs.md "Tile" +0x0a).
constexpr std::uint8_t kTileClaimed = layout::kTileFlag02;  // probably "a settler will work here"
constexpr std::uint8_t kTileLevelling = 0x04;               // a building site changes its height
constexpr std::uint8_t kTileNotForPioneers =
    layout::kTileBlocked | kTileLevelling | layout::kTileBuildingFootprint | layout::kTileOwned;  // 0x4d
constexpr std::uint8_t kTileNotForGeologists =
    layout::kTileBlocked | kTileLevelling | layout::kTileBuildingFootprint;  // 0x0d
constexpr std::uint8_t kNoOwner = 0xff;
constexpr std::uint32_t kNoSavedAnimation = 0xffff;  // Settler::saved_animation of a unit sent without work

// Effect records (AddTimer) of a shot, by what it hits.
constexpr std::uint32_t kShotAtBuilding = 5;
constexpr std::uint32_t kShotAtCatapult = 6;
constexpr std::uint32_t kShotAtShip = 7;

// Animations started on arrival (SetSettlerAnimation ids).
constexpr std::uint32_t kPioneerWorkAnimation = 271;    // 0x10f
constexpr std::uint32_t kGeologistWorkAnimation = 212;  // 0xd4

bool IsShip(SettlerType type) {
    return type == SettlerType::Ferry || type == SettlerType::TradeShip;
}

Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

// The tile (dx, dy) away from the tile at `offset` (the original's
// +-0x4800 / +-0x18 steps).
Tile& TileNear(CGameData* world, std::uint32_t offset, std::int32_t dx, std::int32_t dy) {
    return TileAtOffset(world, offset + static_cast<std::uint32_t>(dx) * kTileRowBytes +
                                   static_cast<std::uint32_t>(dy) * kTileBytes);
}

// The six neighbours in direction order 0..5.
constexpr std::int32_t kSixDx[kDirectionCount] = {1, 1, 0, -1, -1, 0};
constexpr std::int32_t kSixDy[kDirectionCount] = {0, 1, 1, 0, -1, -1};

// Ship jobs whose walk follows waypoints (ShipWalkToHarbour..ShipSailHome).
bool IsShipLegJob(Job job) {
    return job == Job::ShipWalkToHarbour || job == Job::ShipSailWithCargo || job == Job::ShipSailHome;
}

// The step time of a settler entering `tile`: terrain speed plus type
// speed, one tick more for a thief carrying a stolen good; counter = time - 1.
void SetStepTime(Settler& settler, const Tile& tile) {
    const auto terrainTime = static_cast<std::uint8_t>(g_terrainSpeed[tile.terrain]);
    if (settler.art == SettlerType::Thief && settler.slot != 0) {
        settler.step_time = static_cast<std::uint8_t>(
            terrainTime + static_cast<std::uint8_t>(g_settlerTypeSpeed[Value(SettlerType::Thief)]) + 1);
    } else {
        settler.step_time = static_cast<std::uint8_t>(terrainTime + static_cast<std::uint8_t>(g_settlerTypeSpeed[Value(settler.art)]));
    }
    settler.counter = static_cast<std::uint16_t>(settler.step_time - 1u);
}

void StartFrames(Settler& settler) {
    if (settler.frame == 0) {
        settler.frame = 1;
    }
}

void StopFrames(Settler& settler) {
    settler.frame = 0;
    settler.step_time = 0;
}

void SetJobNow(Settler& settler, Job job) {
    settler.job = job;
    settler.counter = 0;
}

// Takes the next waypoint from the path cache into the target.
void PopWaypoint(Settler& settler) {
    settler.target_x = settler.path_cache[0];
    settler.target_y = settler.path_cache[1];
    settler.path_cache[0] = settler.path_cache[2];
    settler.path_cache[1] = settler.path_cache[3];
    settler.path_cache[2] = settler.path_cache[4];
    settler.path_cache[3] = settler.path_cache[5];
    settler.path_cache[4] = kNoWaypoint;
    settler.path_cache[5] = kNoWaypoint;
}

struct Walk {
    CGameData* world;
    std::uint32_t n;
    Settler& s;
    std::uint32_t again;  // EAX
};

// Swaps the walker with the settler `other` on tile (nx, ny) (step
// direction d): the other gets the walker's tile, the opposite direction
// and the step time of the walker's new tile.
Settler& SwapPlaces(Walk& w, std::uint32_t d, std::uint32_t nx, std::uint32_t ny, Tile& next,
                    std::uint32_t other) {
    Settler& s = w.s;
    TileAt(w.world, s.x, s.y).settler = static_cast<std::uint16_t>(other);
    next.settler = static_cast<std::uint16_t>(w.n);
    Settler& o = w.world->settlers[other];
    o.direction = (d + 3) % kDirectionCount;
    o.x = s.x;
    o.y = s.y;
    s.x = static_cast<std::uint16_t>(nx);
    s.y = static_cast<std::uint16_t>(ny);
    SetStepTime(s, next);
    StartFrames(s);
    SetStepTime(o, TileAt(w.world, s.x, s.y));
    StartFrames(o);
    o.path_mode = static_cast<std::uint8_t>(o.path_mode & ~layout::kPathWaiting);
    return o;
}

// The step onto the neighbour in direction d.
Tile& StepTo(Walk& w, std::uint32_t d, std::uint32_t* nxOut, std::uint32_t* nyOut) {
    Settler& s = w.s;
    const std::uint32_t nx = NeighbourXOf(s.x, d);
    const std::uint32_t ny = NeighbourYOf(s.y, d);
    s.direction = d;
    TileAt(w.world, s.x, s.y).settler = 0;
    Tile& next = TileAt(w.world, nx, ny);
    next.settler = static_cast<std::uint16_t>(w.n);
    *nxOut = nx;
    *nyOut = ny;
    return next;
}

// The full step: onto the neighbour, with the new step time.
void Step(Walk& w, std::uint32_t d) {
    std::uint32_t nx = 0, ny = 0;
    Tile& next = StepTo(w, d, &nx, &ny);
    w.s.x = static_cast<std::uint16_t>(nx);
    w.s.y = static_cast<std::uint16_t>(ny);
    SetStepTime(w.s, next);
    StartFrames(w.s);
}

void EnsureOnTile(Walk& w) {
    Tile& tile = TileAt(w.world, w.s.x, w.s.y);
    if (tile.settler != w.n) {
        tile.settler = static_cast<std::uint16_t>(w.n);
    }
}

// The catapult: a unit on seven tiles; its six part settlers follow it.
std::uint32_t WalkSevenTileUnit(Walk& w) {
    CGameData* world = w.world;
    Settler& s = w.s;
    const std::uint32_t at = TileOffset(s.x, s.y);
    auto isFree = [&](std::int32_t dx, std::int32_t dy) {
        const Tile& t = TileNear(world, at, dx, dy);
        return t.settler == 0 && t.object_number == 0;
    };
    // A part tile is cleared when the three tiles outside it are free.
    struct Outer {
        std::int32_t dx[3], dy[3];
    };
    static constexpr Outer kOuter[kDirectionCount] = {
        {{2, 2, 1}, {0, 1, -1}},    {{2, 2, 1}, {2, 1, 2}},     {{0, -1, 1}, {2, 1, 2}},
        {{-2, -2, -1}, {0, -1, 1}}, {{-2, -2, -1}, {-2, -1, -2}}, {{0, -1, 1}, {-2, -2, -1}}};
    for (std::uint32_t d = 0; d < kDirectionCount; ++d) {
        if (isFree(kOuter[d].dx[0], kOuter[d].dy[0]) && isFree(kOuter[d].dx[1], kOuter[d].dy[1]) &&
            isFree(kOuter[d].dx[2], kOuter[d].dy[2])) {
            TileNear(world, at, kSixDx[d], kSixDy[d]).settler = 0;
        }
    }
    EnsureOnTile(w);
    const std::uint32_t path = S3RE_CALL(kFindPath, Pathing_FindPath)(world, nullptr, w.n);
    if (IsPlainStep(path)) {
        for (std::uint32_t d = 0; d < kDirectionCount; ++d) {
            TileNear(world, at, kSixDx[d], kSixDy[d]).settler = 0;
        }
        Step(w, PathDirection(path));
    } else {
        if (path != kPathNoWay) {
            s.direction = PathDirection(path);
        }
        s.counter = 0;
        StopFrames(s);
    }
    const std::uint32_t here = TileOffset(s.x, s.y);
    std::uint32_t part = w.n;
    for (std::uint32_t d = 0; d < kDirectionCount; ++d) {
        part = world->settlers[part].saved_counter;  // the next part settler
        TileNear(world, here, kSixDx[d], kSixDy[d]).settler = static_cast<std::uint16_t>(part);
    }
    return w.again;
}

// Whether a ferry's way in direction d is crowded: a wedge of 7 rings
// ahead (one side: any settler; the other: settlers on water).
bool CrowdedAhead(CGameData* world, const Settler& s, std::uint32_t d) {
    bool crowded = false;
    for (std::uint32_t ring = 1; ring <= 7; ++ring) {
        std::uint32_t sx = s.x, sy = s.y;
        for (std::uint32_t i = ring; i != 0; --i) {
            sx = NeighbourXOf(sx, d);
            sy = NeighbourYOf(sy, d);
        }
        std::uint32_t px = sx, py = sy;
        const std::uint32_t side1 = (d + 4 - 2) % kDirectionCount;
        for (std::uint32_t i = ring + 1; i != 0; --i) {
            const std::uint32_t size = world->map_size;
            if (px < size && py < size && TileAt(world, px, py).settler != 0) {
                crowded = true;
            }
            px = NeighbourXOf(px, side1);
            py = NeighbourYOf(py, side1);
        }
        const std::uint32_t side2 = (d + 4) % kDirectionCount;
        px = sx;
        py = sy;
        for (std::uint32_t i = ring + 1; i != 0; --i) {
            const std::uint32_t size = world->map_size;
            if (px < size && py < size) {
                const Tile& t = TileAt(world, px, py);
                if ((t.terrain & kTerrainClassMask) == kTerrainClassWater && t.settler != 0) {
                    crowded = true;
                }
            }
            px = NeighbourXOf(px, side2);
            py = NeighbourYOf(py, side2);
        }
    }
    return crowded;
}

// The ship's path search with crowded directions closed (their tiles'
// areas cleared) is compared with a search without; returns the direction
// to take, kPathNoWay or a wait. Updates the disagreement count in
// ship_walk.
std::uint32_t ShipDecision(Walk& w, std::uint32_t first, std::uint32_t path) {
    Settler& s = w.s;
    const bool legJob = s.art != SettlerType::Ferry && IsShipLegJob(s.job);
    auto back = [&]() { return static_cast<std::uint32_t>(((s.ship_walk & kShipWalkDirection) + 3) % kDirectionCount); };
    auto disagree = [&]() { s.ship_walk = static_cast<std::uint8_t>(s.ship_walk + kShipWalkCountStep); };
    auto agree = [&]() {
        if (legJob) {
            disagree();  // on a waypoint leg every step counts
        } else {
            s.ship_walk = static_cast<std::uint8_t>(s.ship_walk & kShipWalkDirection);
        }
    };
    if (path == first) {
        if (path >= kDirectionCount) {
            disagree();
        } else if (!legJob) {
            s.ship_walk = static_cast<std::uint8_t>(s.ship_walk & kShipWalkDirection);
        }
        return path;
    }
    if (path >= kDirectionCount) {
        disagree();
        return path;
    }
    // A first result of 6, 7 or above 13 (no wait with a direction): no way.
    if (first >= kDirectionCount && (first < kPathWait || first > (kPathWait | 5))) {
        disagree();
        return kPathNoWay;
    }
    // Accepted: the first search's direction or one of its neighbours,
    // unless that is straight back.
    const std::uint32_t c = PathDirection(first);
    const std::uint32_t left = (c - 1) % kDirectionCount;
    const std::uint32_t right = (c + 1) % kDirectionCount;
    if ((path == c || path == left || path == right) && path != back()) {
        agree();
        return path;
    }
    const std::uint32_t wait = (s.ship_walk & kShipWalkDirection) | kPathWait;
    disagree();
    return wait;
}

// Ferries, and trade ships while ship_walk != 255.
std::uint32_t WalkShip(Walk& w) {
    CGameData* world = w.world;
    Settler& s = w.s;
    const std::uint32_t at = TileOffset(s.x, s.y);
    std::uint16_t savedAreas[kDirectionCount];
    for (std::uint32_t d = 0; d < kDirectionCount; ++d) {
        savedAreas[d] = TileNear(world, at, kSixDx[d], kSixDy[d]).area;
    }
    const std::uint32_t first = S3RE_CALL(kFindPath, Pathing_FindPath)(world, nullptr, w.n);
    for (std::uint32_t d = 0; d < kDirectionCount; ++d) {
        if (CrowdedAhead(world, s, d)) {
            const std::uint32_t nx = NeighbourXOf(s.x, d);
            const std::uint32_t ny = NeighbourYOf(s.y, d);
            TileAt(world, nx, ny).area = 0;
        }
    }
    EnsureOnTile(w);
    std::uint32_t path = S3RE_CALL(kFindPath, Pathing_FindPath)(world, nullptr, w.n);
    {
        const std::uint8_t count = s.ship_walk;
        const std::uint32_t direction = count & kShipWalkDirection;
        if ((direction == 6 || direction == 7) && count != kShipWalksLikeSettler) {
            GameDebugLog(texts::kIllegalWalkCount, static_cast<std::uint32_t>(count), w.n);
            s.ship_walk = static_cast<std::uint8_t>(s.ship_walk & ~kShipWalkDirection);
        }
    }
    path = ShipDecision(w, first, path);
    bool wait = false;
    const std::uint8_t count = s.ship_walk;
    if (count >= kShipWalkGiveUp) {
        if (s.art == SettlerType::TradeShip && IsShipLegJob(s.job)) {
            s.ship_walk = kShipWalksLikeSettler;
        } else {
            s.ship_walk = static_cast<std::uint8_t>(count & kShipWalkDirection);
            w.again = 1;
            SetJobNow(s, Job::UnitIdle);
            s.frame = 0;
        }
        wait = true;
    } else if (path == kPathNoWay) {
        wait = true;
    } else if (IsPlainStep(path)) {
        const std::uint32_t d = PathDirection(path);
        if (s.art != SettlerType::Ferry && IsShipLegJob(s.job)) {
            s.ship_walk = static_cast<std::uint8_t>((count & ~kShipWalkDirection) | d);
        } else {
            s.ship_walk = static_cast<std::uint8_t>(d);
        }
        Step(w, d);
    } else if ((path & kPathWait) != 0) {
        s.direction = PathDirection(path);
        wait = true;
    } else if ((path & kPathSwap) != 0) {
        const std::uint32_t d = PathDirection(path);
        const std::uint32_t nx = NeighbourXOf(s.x, d);
        const std::uint32_t ny = NeighbourYOf(s.y, d);
        s.direction = d;
        Tile& next = TileAt(world, nx, ny);
        SwapPlaces(w, d, nx, ny, next, next.settler);
    }
    if (wait) {
        s.counter = kShipWaitTicks;
        StopFrames(s);
    }
    for (std::uint32_t d = 0; d < kDirectionCount; ++d) {
        TileNear(world, at, kSixDx[d], kSixDy[d]).area = savedAreas[d];
    }
    return w.again;
}

// Every other walker.
std::uint32_t WalkOne(Walk& w) {
    CGameData* world = w.world;
    Settler& s = w.s;
    if (TileAt(world, s.x, s.y).settler != w.n) {
        GameDebugLog(texts::kNotThere, w.n, static_cast<std::uint32_t>(s.owner), static_cast<std::uint32_t>(s.art),
                     static_cast<std::uint32_t>(s.job));
        TileAt(world, s.x, s.y).settler = static_cast<std::uint16_t>(w.n);
    }
    const std::uint32_t path = S3RE_CALL(kFindPath, Pathing_FindPath)(world, nullptr, w.n);
    if (path == kPathNoWay) {
        if (!IsShip(s.art)) {
            world->ResetSettlerToIdle(w.n);
        }
        return w.again;
    }
    if (IsPlainStep(path)) {
        const std::uint32_t d = PathDirection(path);
        std::uint32_t nx = 0, ny = 0;
        Tile& next = StepTo(w, d, &nx, &ny);
        // Carriers with goods wear paths three times as fast as other civilians.
        if (s.job == Job::CarrierWalkToBuilding || s.job == Job::CarrierWalkToTargetPile) {
            world->AddTileTraffic(nx, ny);
            world->AddTileTraffic(nx, ny);
            world->AddTileTraffic(nx, ny);
        } else if (ClassOf(s) == SettlerClass::Civilian) {
            world->AddTileTraffic(nx, ny);
        }
        s.x = static_cast<std::uint16_t>(nx);
        s.y = static_cast<std::uint16_t>(ny);
        SetStepTime(s, next);
        StartFrames(s);
        return w.again;
    }
    if ((path & kPathWait) != 0) {
        s.direction = PathDirection(path);
        s.counter = 0;
        StopFrames(s);
        return w.again;
    }
    if ((path & kPathSwap) == 0) {
        return w.again;
    }
    // Swap places with the settler in the way, unless that is a civilian of
    // another player at work there.
    const std::uint32_t d = PathDirection(path);
    const std::uint32_t nx = NeighbourXOf(s.x, d);
    const std::uint32_t ny = NeighbourYOf(s.y, d);
    s.direction = d;
    Tile& next = TileAt(world, nx, ny);
    const std::uint32_t other = next.settler;
    const Settler& blocker = world->settlers[other];
    if (ClassOf(blocker) == SettlerClass::Civilian && blocker.job != Job::WalkToOwnArea &&
        blocker.job != Job::SeekOwnArea) {
        const Tile& here = TileAt(world, s.x, s.y);
        if (here.owner != blocker.owner) {
            GameDebugLog(texts::kIllegalSwap, static_cast<std::uint32_t>(here.owner),
                         static_cast<std::uint32_t>(blocker.owner), static_cast<std::uint32_t>(here.area),
                         static_cast<std::uint32_t>(next.area));
            s.counter = 0;
            world->ResetSettlerToIdle(other);
            return w.again;
        }
    }
    Settler& o = SwapPlaces(w, d, nx, ny, next, other);
    // An idle settler pushed aside starts stepping aside (job 1 -> 2, 55 -> 53).
    if ((world->IsSettlerJob01Or37(static_cast<std::uint32_t>(o.job)) & 0xff) != 0) {
        o.target_x = o.x;
        o.target_y = o.y;
        o.job = static_cast<SettlerJob>(
            static_cast<std::uint16_t>(world->JobAfter01Or37(static_cast<std::uint32_t>(Value(o.job)))));
    }
    return w.again;
}

std::uint32_t WalkStep(Walk& w) {
    CGameData* world = w.world;
    Settler& s = w.s;
    const auto size = static_cast<std::int32_t>(world->map_size);
    if (static_cast<std::int32_t>(s.target_x) >= size || static_cast<std::int32_t>(s.target_y) >= size) {
        GameDebugLog(texts::kSpotOutOfMap);
        GameDebugLog(texts::kFiveNumbers, static_cast<std::uint32_t>(s.target_x), static_cast<std::uint32_t>(s.target_y),
                     static_cast<std::uint32_t>(s.art), static_cast<std::uint32_t>(s.job), w.n);
    }
    if (s.art == SettlerType::Catapult) {
        return WalkSevenTileUnit(w);
    }
    if (s.art == SettlerType::Ferry ||
        (s.art == SettlerType::TradeShip && s.ship_walk != kShipWalksLikeSettler)) {
        return WalkShip(w);
    }
    return WalkOne(w);
}

bool IsMilitaryBuilding(const layout::Building& building) {
    const BuildingType type = building.art;
    return type == BuildingType::SmallTower || type == BuildingType::LargeTower || type == BuildingType::Castle;
}

// Whether a guarding soldier (job GuardBuilding) stands within 7 tiles of (x, y).
bool Guarded(CGameData* world, std::uint32_t x, std::uint32_t y) {
    for (std::uint32_t j = 0; world->offsets[j].distance < 7; ++j) {
        const std::uint32_t qx = static_cast<std::uint32_t>(world->offsets[j].dx) + x;
        const std::uint32_t qy = static_cast<std::uint32_t>(world->offsets[j].dy) + y;
        if (world->IsOnMap(qx, qy) == 0) {
            continue;
        }
        const std::uint32_t guard = TileAt(world, qx, qy).settler;
        if (guard != 0 && ClassOf(world->settlers[guard]) != SettlerClass::Civilian &&
            world->settlers[guard].job == Job::GuardBuilding) {
            return true;
        }
    }
    return false;
}

// A random value below `limit` from a 16-bit roll.
std::uint32_t Scale(std::uint32_t roll, std::uint32_t limit) {
    return (roll * limit) >> 16;
}

// A soldier (state kWalkStateShoot) at its post looks for something to shoot
// at around (path_cache[2], [3]). Returns whether it shot.
bool SoldierShoot(Walk& w) {
    CGameData* world = w.world;
    Settler& s = w.s;
    const std::uint32_t cx = s.path_cache[2], cy = s.path_cache[3];
    GameDebugLog(texts::kSearchTarget, cx, cy);
    std::uint32_t kind = 0;    // kShotAt*, 0 = nothing found
    std::uint32_t target = 0;  // its record number
    std::uint32_t tx = 0, ty = 0;
    // The building tile looked at last (the original keeps it in a local
    // that is only set on building tiles; see the known difference above).
    std::uint32_t lastBuilding = 0;
    const layout::Player& me = world->players[s.owner];
    const bool amazon = me.race == Race::Amazon;
    for (std::uint32_t i = 0; world->offsets[i].distance < 5 && kind == 0; ++i) {
        const std::uint32_t px = static_cast<std::uint32_t>(world->offsets[i].dx) + cx;
        const std::uint32_t py = static_cast<std::uint32_t>(world->offsets[i].dy) + cy;
        if (world->IsOnMap(px, py) == 0) {
            continue;
        }
        const Tile& t = TileAt(world, px, py);
        if ((t.flags & layout::kTileHasBuilding) != 0) {
            const std::uint32_t number = t.object_number;
            lastBuilding = number;
            const layout::Building& b = world->buildings[number];
            if (world->players[b.owner].team == me.team) {
                continue;
            }
            // Amazons shoot at every building, the others at military ones.
            if (!IsMilitaryBuilding(b) && !amazon) {
                continue;
            }
            if (Guarded(world, px, py)) {
                continue;
            }
            tx = b.x;
            ty = b.y;
            GameDebugLog(texts::kAttackBuilding);
            kind = kShotAtBuilding;
            target = number;
        } else if (t.settler != 0) {
            const std::uint32_t number = t.settler;
            const Settler& o = world->settlers[number];
            if (world->players[o.owner].team == me.team) {
                continue;
            }
            if (o.art == SettlerType::Catapult) {
                tx = o.x;
                ty = o.y;
                GameDebugLog(texts::kAttackCatapult);
                kind = kShotAtCatapult;
                target = number;
            } else if (IsShip(o.art) && o.job != Job::ShipBeingBuilt) {
                kind = kShotAtShip;
                target = number;
                tx = o.x;
                ty = o.y;
            }
        }
    }
    if (kind == 0) {
        return false;
    }
    // Shoot only at targets out of reach on foot.
    const std::uint32_t minimumRange = amazon ? 3 : 10;
    if (S3RE_CALL(kTileDistance, TileDistance)(s.x, s.y, tx, ty) <
        minimumRange) {
        return false;
    }
    if (!amazon) {
        --s.ammunition;
    }
    // The delay before the shot lands, a random share of shots per race
    // (rolls are 0..65535; the order of the Random calls matters).
    std::uint32_t delay = 0;
    auto roll = [&]() {
        return static_cast<std::uint32_t>(world->Random() & 0xffff);
    };
    switch (me.race) {
    case Race::Roman: delay = roll() > 32000 ? Scale(roll(), 60) + 60 : 0; break;
    case Race::Egyptian: delay = roll() > 20000 ? Scale(roll(), 80) + 80 : 0; break;
    case Race::Asian: delay = roll() > 15000 ? Scale(roll(), 100) + 100 : 0; break;
    case Race::Amazon: delay = roll() > 20000 ? world->buildings[lastBuilding].hit_points + 1u : 0; break;
    default: break;
    }
    if (delay == 0) {
        // Aim a little off: one of the offsets 36..98 (rings 3..5).
        const std::uint32_t k = Scale(roll(), 63) + 36;
        const layout::MapOffset& off = world->offsets[k];
        if (world->IsOnMap(tx + static_cast<std::uint32_t>(off.dx), ty + static_cast<std::uint32_t>(off.dy)) != 0) {
            tx += static_cast<std::uint32_t>(world->offsets[k].dx);
            ty += static_cast<std::uint32_t>(world->offsets[k].dy);
        }
    }
    s.counter = static_cast<std::uint16_t>(static_cast<std::uint16_t>(g_raceShotTime[Value(me.race)]) - 1u);
    // Bit 15 on top of the direction: unknown, probably "shooting".
    s.direction = S3RE_CALL(kDirectionFromDelta, DirectionFromDelta)(tx - s.x, ty - s.y) + 0x8000;
    s.job = Job::Shoot;
    if (amazon) {
        s.ammunition = 6;
    }
    const std::uint32_t x = s.x, y = s.y;
    const std::uint32_t targetScreenY = world->TileScreenY(tx, ty);
    const std::uint32_t targetScreenX = world->TileScreenX(tx, ty);
    const std::uint32_t screenY = world->TileScreenY(x, y);
    const std::uint32_t screenX = world->TileScreenX(s.x, s.y);
    const std::uint32_t projectile =
        world->map_effects.SpawnProjectile(static_cast<std::uint32_t>(g_gameTick), static_cast<std::uint32_t>(me.race),
                                           screenX, screenY, x, y, targetScreenX, targetScreenY, tx, ty);
    world->AddTimer(kind, projectile, target, delay, 0u, 0u, 0u, 0u, 0u, 0u);
    return true;
}

// A land unit (state kWalkStateBoardShip) at the shore looks for a friendly
// ferry within radius 15 with room, and a shore tile (same walk region)
// next to it: there it boards, otherwise it walks there. Returns whether
// it found one.
bool BoardShip(Walk& w) {
    CGameData* world = w.world;
    Settler& s = w.s;
    bool found = false;
    std::uint32_t ship = 0, bx = 0, by = 0, side = 0;
    for (std::uint32_t i = 0; world->offsets[i].distance < 15 && !found; ++i) {
        const std::uint32_t px = s.x + static_cast<std::uint32_t>(world->offsets[i].dx);
        const std::uint32_t py = s.y + static_cast<std::uint32_t>(world->offsets[i].dy);
        if (px >= world->map_size || py >= world->map_size) {
            continue;
        }
        ship = TileAt(world, px, py).settler;
        if (ship == 0) {
            continue;
        }
        const Settler& boat = world->settlers[ship];
        if (boat.art != SettlerType::Ferry || boat.job == Job::ShipBeingBuilt ||
            world->players[boat.owner].team != world->players[s.owner].team) {
            continue;
        }
        const std::uint8_t water = TileAt(world, boat.x, boat.y).terrain;
        if (water != kTerrainWater5 && water != kTerrainWater6) {
            continue;
        }
        if (static_cast<std::int32_t>(boat.passengers) >= g_raceShipCapacity[Value(world->players[boat.owner].race)]) {
            continue;
        }
        // Rays in the six directions, up to eight tiles from the ferry.
        std::uint32_t xs[kDirectionCount], ys[kDirectionCount];
        for (std::uint32_t d = 0; d < kDirectionCount; ++d) {
            xs[d] = boat.x;
            ys[d] = boat.y;
        }
        for (std::uint32_t ring = 0; ring < 8 && !found; ++ring) {
            for (std::uint32_t d = 0; d < kDirectionCount; ++d) {
                xs[d] = NeighbourXOf(xs[d], d);
                ys[d] = NeighbourYOf(ys[d], d);
                if (xs[d] < world->map_size && ys[d] < world->map_size) {
                    const Tile& shore = TileAt(world, xs[d], ys[d]);
                    if (shore.terrain == kTerrainShore && shore.walk_region == TileAt(world, s.x, s.y).walk_region) {
                        found = true;
                        bx = xs[d];
                        by = ys[d];
                        side = d;
                    }
                }
            }
        }
    }
    if (!found) {
        return false;
    }
    Settler& boat = world->settlers[ship];
    boat.direction = side;
    if (s.x != bx || s.y != by) {
        s.target_x = static_cast<std::uint16_t>(bx);
        s.target_y = static_cast<std::uint16_t>(by);
        SetJobNow(s, Job::UnitWalk);
        return true;
    }
    // Board: leave the player's idle list, join the ferry's passenger list.
    if (s.prev != 0) {
        world->settlers[s.prev].next = s.next;
    } else {
        world->players[s.owner].settler_lists[Value(s.art)] = s.next;
    }
    if (s.next != 0) {
        world->settlers[s.next].prev = s.prev;
    }
    world->RemoveSettlerFromLists(w.n);
    ++boat.passengers;
    s.next = boat.next;
    boat.next = static_cast<std::uint16_t>(w.n);
    TileAt(world, s.x, s.y).settler = 0;
    s.walk_state = 0;
    SetJobNow(s, Job::OnBoard);
    return true;
}

// The land units that can board a ferry.
bool CanBoardShip(SettlerType type) {
    using S = SettlerType;
    static constexpr S kLandUnits[] = {S::Swordsman1, S::Bowman1,    S::Pikeman1, S::Swordsman2, S::Bowman2,
                                       S::Pikeman2,   S::Swordsman3, S::Bowman3,  S::Pikeman3,   S::Geologist,
                                       S::Pioneer,    S::Thief,      S::Mage};
    for (const S unit : kLandUnits) {
        if (type == unit) {
            return true;
        }
    }
    return false;
}

// A pioneer that walked to a tile claims it if it is free and not its
// player's; returns whether it started working.
bool PioneerArrives(Walk& w) {
    Settler& s = w.s;
    Tile& t = TileAt(w.world, s.x, s.y);
    const std::uint8_t flags = t.flags;
    if ((flags & kTileNotForPioneers) == 0 && (t.owner == kNoOwner || t.owner != s.owner)) {
        s.job = Job::PioneerWork;
        w.world->SetSettlerAnimation(w.n, kPioneerWorkAnimation);
        return true;
    }
    t.flags = static_cast<std::uint8_t>(flags & ~kTileClaimed);
    return false;
}

// A geologist that walked to a tile examines it if it is a free mountain
// tile without objects on it and its six neighbours.
bool GeologistArrives(Walk& w) {
    Settler& s = w.s;
    const std::uint32_t at = TileOffset(s.x, s.y);
    Tile& t = TileAtOffset(w.world, at);
    const std::uint8_t flags = t.flags;
    if ((flags & kTileNotForGeologists) == 0 && (t.terrain & kTerrainClassMask) == kTerrainClassMountain &&
        t.object == 0 && TileNear(w.world, at, -1, 0).object == 0 && TileNear(w.world, at, 1, 0).object == 0 &&
        TileNear(w.world, at, 0, -1).object == 0 && TileNear(w.world, at, 0, 1).object == 0 &&
        TileNear(w.world, at, -1, -1).object == 0 && TileNear(w.world, at, 1, 1).object == 0) {
        s.job = Job::GeologistWork;
        w.world->SetSettlerAnimation(w.n, kGeologistWorkAnimation);
        return true;
    }
    t.flags = static_cast<std::uint8_t>(flags & ~kTileClaimed);
    return false;
}

// Jobs UnitWalk and UnitWalkCountdown at their target: the walk states (+0x1a), then
// pioneers and geologists, then the path cache.
std::uint32_t ArriveWaiting(Walk& w) {
    CGameData* world = w.world;
    Settler& s = w.s;
    bool handled = false;
    const std::uint8_t state = s.walk_state;
    const bool thief = s.art == SettlerType::Thief;
    if (state == kWalkStateThiefBack && thief) {
        SetJobNow(s, Job::UnitIdle);
        w.again = 1;
        handled = true;
    } else if (state == kWalkStateThiefStole && thief) {
        world->SetSettlerTarget(w.n, static_cast<std::uint32_t>(s.path_cache[0]),
                                static_cast<std::uint32_t>(s.path_cache[1]));
        s.counter = 0;
        s.job = Job::UnitWalk;
        s.walk_state = kWalkStateThiefBack;
        handled = true;
    } else if (state == kWalkStateThiefArrived && thief) {
        SetJobNow(s, Job::ThiefChoosePile);
        handled = true;
    } else if (state == kWalkStateShoot && s.ammunition != 0 && s.path_cache[4] == kNearMark &&
               S3RE_CALL(kTileDistance, TileDistance)(s.x, s.y, s.path_cache[2], s.path_cache[3]) < s.path_cache[5]) {
        handled = SoldierShoot(w);
    } else if (state == kWalkStateBoardShip && CanBoardShip(s.art)) {
        handled = BoardShip(w);
        if (!handled) {
            s.walk_state = 0;
        }
    }
    if (s.art == SettlerType::Pioneer && s.saved_animation != kNoSavedAnimation && PioneerArrives(w)) {
        handled = true;
    }
    if (s.art == SettlerType::Geologist && s.saved_animation != kNoSavedAnimation && GeologistArrives(w)) {
        return w.again;
    }
    if (handled) {
        return w.again;
    }
    if (s.path_cache[0] != kNoWaypoint) {
        s.target_x = s.path_cache[0];
        if (s.path_cache[4] == kPatrolMark) {
            // Patrol: the two waypoints swap places.
            s.target_y = s.path_cache[1];
            s.path_cache[0] = s.path_cache[2];
            s.path_cache[1] = s.path_cache[3];
            s.path_cache[2] = s.target_x;
            s.path_cache[3] = s.target_y;
        } else {
            PopWaypoint(s);
        }
        s.counter = 0;
        s.job = Job::UnitWalk;
        s.walk_state = 0;
        return w.again;
    }
    SetJobNow(s, Job::UnitIdle);
    s.frame = 0;
    return 1;
}

// WalkToOwnArea: a unit reaches the area it was sent to; outside its own
// area it loses 2 health per try, and dies below 3.
std::uint32_t ArriveSoldierAtArea(Walk& w) {
    CGameData* world = w.world;
    Settler& s = w.s;
    const std::uint32_t x = s.x, y = s.y;
    const std::uint32_t area = TileAt(world, x, y).area;
    if (area != 0 && area < layout::kTileAreaWater) {
        if (world->areas[area].player == s.owner) {
            world->ClearSettlerJob(w.n);
            s.counter = 0;
            return w.again;
        }
        if (s.health < 3) {
            // The original passes the race with the upper bytes of
            // area * 0x2e0 (left in EDX); only the low byte is used.
            const std::uint32_t raceWord = ((area * 0x2e0u) & 0xffffff00u) | Value(s.race);
            const std::uint32_t colour = g_playerColourIndex[s.owner];
            const std::uint32_t screenY = world->TileScreenY(x, y);
            const std::uint32_t screenX = world->TileScreenX(s.x, s.y);
            world->map_effects.Spawn_544e70(static_cast<std::uint32_t>(g_gameTick), screenX, screenY, x, y, colour,
                                            raceWord);
            s.owner = kNoOwner;  // the record is free again
            TileAt(world, s.x, s.y).settler = 0;
            s.counter = 0;
            return w.again;
        }
        s.health = static_cast<std::uint8_t>(s.health - 2);
    }
    SetJobNow(s, Job::SeekOwnArea);
    return w.again;
}

// Ships' waypoint jobs: the next waypoint, unless the cache is empty or
// it lies in another region/area (then `stop` becomes the job).
template <typename Same>
std::uint32_t ArriveShipLeg(Walk& w, Job stop, Same same) {
    Settler& s = w.s;
    if (s.path_cache[0] == kNoWaypoint) {
        s.job = stop;
    } else {
        PopWaypoint(s);
        if (!same(TileAt(w.world, s.x, s.y), TileAt(w.world, s.target_x, s.target_y))) {
            s.job = stop;
        }
    }
    s.counter = 0;
    return w.again;
}

std::uint32_t MoveIntoBuilding(Walk& w, Job job, std::uint32_t animation) {
    w.world->MoveSettlerToBuildingTileA(w.n);
    w.s.job = job;
    w.world->SetSettlerAnimation(w.n, animation);
    return w.again;
}

// The walking job's next step at the target.
std::uint32_t Arrive(Walk& w) {
    Settler& s = w.s;
    auto next = [&](Job job) {
        SetJobNow(s, job);
        return w.again;
    };
    auto sameRegion = [](const Tile& a, const Tile& b) { return a.walk_region == b.walk_region; };
    auto sameArea = [](const Tile& a, const Tile& b) { return a.area == b.area; };
    switch (s.job) {
    case Job::StepAside:
        SetJobNow(s, Job::Nothing);
        return 1;
    case Job::WalkToWork: return next(Job::ArriveAtWork);
    case Job::DiggerWalkToSpot: return next(Job::DiggerLevel);
    case Job::CarrierWalkToPile: return next(Job::CarrierAtPile);
    case Job::CarrierWalkToBuilding: return next(Job::CarrierAtBuilding);
    case Job::BuilderWalkToWait: return next(Job::BuilderStart);
    case Job::BuilderWalkToSpot: return next(Job::BuilderBuild);
    case Job::WoodcutterWalkToTree: return next(Job::WoodcutterAtTree);
    case Job::StonecutterWalkToStone: return next(Job::StonecutterAtStone);
    case Job::WoodcutterWalkHome: return next(Job::WoodcutterHome);
    case Job::StonecutterWalkHome: return next(Job::StonecutterHome);
    case Job::ForesterWalkToSpot: return next(Job::ForesterAtSpot);
    case Job::ForesterWalkHome: return MoveIntoBuilding(w, Job::ForesterBackIn, 27);
    case Job::UnitWalk:
    case Job::UnitWalkCountdown: return ArriveWaiting(w);
    case Job::CarrierWalkToSourcePile: return next(Job::CarrierAtSourcePile);
    case Job::CarrierWalkToTargetPile: return next(Job::CarrierAtTargetPile);
    case Job::CarrierWalkToTool: return next(Job::CarrierTakeTool);
    case Job::FarmerWalkToSow: return next(Job::FarmerSow);
    case Job::FarmerWalkHome: return MoveIntoBuilding(w, Job::FarmerBackIn, 157);
    case Job::FarmerWalkHomeLoaded: return next(Job::FarmerHome);
    case Job::FarmerWalkToHarvest: return next(Job::FarmerAtField);
    case Job::WalkToOwnArea: return ArriveSoldierAtArea(w);
    case Job::FisherWalkToWater: return next(Job::FisherCast);
    case Job::FisherWalkHome: return next(Job::FisherHome);
    case Job::WaterworkerWalkToWater: return next(Job::WaterworkerDraw);
    case Job::WaterworkerWalkHome: return next(Job::WaterworkerHome);
    case Job::RiceFarmerWalkToPlant: return next(Job::RiceFarmerPlant);
    case Job::RiceFarmerWalkHome: return MoveIntoBuilding(w, Job::RiceFarmerBackIn, 225);
    case Job::RiceFarmerWalkHomeLoaded: return next(Job::RiceFarmerHome);
    case Job::RiceFarmerWalkToHarvest: return next(Job::RiceFarmerAtField);
    case Job::WinegrowerWalkToPlant: return next(Job::WinegrowerPlant);
    case Job::WinegrowerWalkHome: return MoveIntoBuilding(w, Job::WinegrowerBackIn, 234);
    case Job::WinegrowerWalkHomeLoaded: return next(Job::WinegrowerHome);
    case Job::WinegrowerWalkToHarvest: return next(Job::WinegrowerAtField);
    case Job::DonkeyWalkToPile: return next(Job::DonkeyLoad);
    case Job::DonkeyWalkToMarket: return ArriveShipLeg(w, Job::DonkeyUnload, sameRegion);
    case Job::ShipyardWalkToSlipway: return next(Job::ShipyardBuild);
    case Job::ShipyardWalkHome: return MoveIntoBuilding(w, Job::ShipyardBackIn, 276);
    case Job::OnBoard:
        s.counter = 0;
        return w.again;
    case Job::ShipWalkToHarbour: return next(Job::ShipLoad);
    case Job::ShipSailWithCargo: return ArriveShipLeg(w, Job::ShipUnload, sameArea);
    case Job::ShipSailHome: return ArriveShipLeg(w, Job::New, sameArea);
    case Job::DonkeyWalkHome: return ArriveShipLeg(w, Job::New, sameRegion);
    case Job::BeekeeperWalkToHiveSpot: return next(Job::BeekeeperPlaceHive);
    case Job::BeekeeperWalkHome: return MoveIntoBuilding(w, Job::BeekeeperGoIn, 509);
    case Job::BeekeeperWalkToHive: return next(Job::BeekeeperHarvest);
    case Job::BeekeeperWalkHomeLoaded: return next(Job::BeekeeperHome);
    default: return w.again;
    }
}

}  // namespace

// Purpose: One step of a walking settler: it moves a tile towards its target (finding the way,
// waiting for or swapping with settlers in the way), or, when it has arrived, goes on with the
// next part of its job (soldiers look for targets to shoot at, settlers board ships, ships follow
// their waypoints).
std::uint32_t __fastcall CGameData_WalkSettler(CGameData* world, void*, std::uint32_t settler) {
    Settler& s = world->settlers[settler];
    Walk w{world, settler, s, 0};
    const std::uint32_t frames = s.art == SettlerType::Catapult ? kCatapultWalkFrames : kWalkFrames;
    s.frame = static_cast<std::uint8_t>((static_cast<std::uint32_t>(s.frame) + s.step_time) % frames);
    if (s.x != s.target_x || s.y != s.target_y) {
        if (s.path_cache[4] != kNearMark ||
            S3RE_CALL(kTileDistance, TileDistance)(s.x, s.y, s.path_cache[2], s.path_cache[3]) >= s.path_cache[5]) {
            return WalkStep(w);
        }
    }
    s.frame = 0;
    return Arrive(w);
}

using WalkFn = decltype(&CGameData_WalkSettler);
S3RE_HOOK(0x00500860, CGameData_WalkSettler, WalkFn, Original_CGameData_WalkSettler, CGameData_WalkSettler);

}  // namespace s3re::game

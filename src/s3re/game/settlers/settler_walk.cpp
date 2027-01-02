// Walking settlers (UpdateSettlers' walking jobs) and the job lists the pathfinder uses.
//
// Known difference: Amazon soldiers that shoot at a catapult or ship with a delay roll above 20000 take the delay from the
// building last looked at in the target search (+0x38 + 1); when no building was looked at, the original reads an
// uninitialized variable; ours uses building 0.

#include "game/environment/map_effects.h"
#include "game/map/map_directions.h"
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
#include "game/record_lists.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/typed_fields.h"
#include "game/records.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

using layout::Tile;
using layout::TimerType;
using Job = SettlerJob;

// UpdateSettlers' walking jobs (IsWalkingJob's list, CGameData::IsWalkingJob).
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

// (The whole number is compared.)
bool InWalkingList(int job) {
    for (const Job walking : kWalkingJobs) {
        if (job == Value(walking)) {
            return true;
        }
    }
    return false;
}

constexpr std::uint8_t kTrafficSaturated = 255;
constexpr std::uint8_t kTrafficMakesPath = 12;

}  // namespace

// 0x503940: Counts a settler's step onto a tile; tiles walked on often enough become paths.
void CGameData::AddTileTraffic(int x, int y) {
    Tile& tile = TileAtOffset(this, TileOffset(x, y));
    if (tile.traffic == kTrafficSaturated) {
        return;
    }
    ++tile.traffic;
    if (tile.traffic < kTrafficMakesPath) {
        return;
    }
    WearPath(x, y);
}

// 0x4fa6d0: Whether a job is one of the walking jobs (the settler is on its way somewhere).
bool CGameData::IsWalkingJob(SettlerJob job) { return InWalkingList(Value(job)); }

// 0x4fa880: Whether a settler with this job stays where it is (it is neither walking nor idle), so the pathfinder
// treats its tile as blocked.
bool CGameData::IsStationaryJob(SettlerJob job) { return !IsWalkingJob(job) && !IsIdleJob(job); }

S3RE_METHOD(0x00503940, CGameData::AddTileTraffic);
S3RE_METHOD(0x004fa6d0, CGameData::IsWalkingJob);
S3RE_METHOD(0x004fa880, CGameData::IsStationaryJob);

// ---------------------------------------------------------------------------
// WalkSettler
// ---------------------------------------------------------------------------

namespace {

using layout::Settler;

// Settler::path_cache: up to three waypoints (x, y); [4] can instead mark
// how the walk ends.
constexpr std::uint16_t kNoWaypoint = 0xffff;
constexpr std::uint16_t kPatrolMark = 0xfffe;  // path_cache[4]: swap the two waypoints
constexpr std::uint16_t kNearMark = 0xfffd;    // path_cache[4]: (pc[2], pc[3]) within pc[5] steps is enough

constexpr std::uint8_t kShipWalksLikeSettler = 0xff;  // Settler::ship_walk of a trade ship on a route
constexpr std::uint8_t kShipWalkDirection = 0x07;     // its low three bits: the last direction
constexpr std::uint8_t kShipWalkCountStep = 0x08;     // the rest: disagreeing path searches
constexpr std::uint8_t kShipWalkGiveUp = 0xf8;        // 31 disagreements

constexpr int kWalkFrames = 12;          // Settler::frame cycles through 12 frames ...
constexpr int kCatapultWalkFrames = 36;  // ... the catapult's through 36
constexpr std::uint16_t kShipWaitTicks = 7;

// Settler::walk_state of the jobs UnitWalk / UnitWalkCountdown at their target.
constexpr std::uint8_t kWalkStateBoardShip = 1;     // land units: board a ferry
constexpr std::uint8_t kWalkStateShoot = 2;         // soldiers at their post
constexpr std::uint8_t kWalkStateThiefArrived = 3;  // probably: the thief is at the enemy's piles
constexpr std::uint8_t kWalkStateThiefStole = 4;    // probably: going back with the stolen good
constexpr std::uint8_t kWalkStateThiefBack = 5;

// Tile flags used here beyond layout.h's (re/structs.md "Tile").
using layout::kTileClaimed;
constexpr std::uint8_t kTileLevelling = 0x04;  // a building site changes its height
constexpr std::uint8_t kTileNotForPioneers =
    layout::kTileBlocked | kTileLevelling | layout::kTileBuildingFootprint | layout::kTileOwned;  // 0x4d
constexpr std::uint8_t kTileNotForGeologists =
    layout::kTileBlocked | kTileLevelling | layout::kTileBuildingFootprint;  // 0x0d
constexpr std::uint8_t kNoOwner = 0xff;
constexpr int kNoSavedAnimation = 0xffff;  // Settler::saved_animation of a unit sent without work

// Animations started on arrival (SetSettlerAnimation ids).
constexpr int kPioneerWorkAnimation = 271;    // 0x10f
constexpr int kGeologistWorkAnimation = 212;  // 0xd4

bool IsShip(SettlerType type) { return type == SettlerType::Ferry || type == SettlerType::TradeShip; }

// The six neighbours in direction order 0..5.
constexpr int kSixDx[kDirectionCount] = {1, 1, 0, -1, -1, 0};
constexpr int kSixDy[kDirectionCount] = {0, 1, 1, 0, -1, -1};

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
        settler.step_time =
            static_cast<std::uint8_t>(terrainTime + static_cast<std::uint8_t>(g_settlerTypeSpeed[Value(settler.art)]));
    }
    settler.counter = static_cast<std::uint16_t>(settler.step_time - 1);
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
    int n;
    Settler& s;
    bool again = false;  // the settler's new job gets its turn at once
};

// Swaps the walker with the settler `other` on tile (nx, ny) (step
// direction d): the other gets the walker's tile, the opposite direction
// and the step time of the walker's new tile.
Settler& SwapPlaces(Walk& w, int d, int nx, int ny, Tile& next, int other) {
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
Tile& StepTo(Walk& w, int d) {
    Settler& s = w.s;
    s.direction = d;
    TileAt(w.world, s.x, s.y).settler = 0;
    s.x = static_cast<std::uint16_t>(NeighbourX(s.x, d));
    s.y = static_cast<std::uint16_t>(NeighbourY(s.y, d));
    Tile& next = TileAt(w.world, s.x, s.y);
    next.settler = static_cast<std::uint16_t>(w.n);
    return next;
}

// The full step: onto the neighbour, with the new step time.
void Step(Walk& w, int d) {
    const Tile& next = StepTo(w, d);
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
bool WalkSevenTileUnit(Walk& w) {
    CGameData* world = w.world;
    Settler& s = w.s;
    const int at = TileOffset(s.x, s.y);
    auto isFree = [&](int dx, int dy) {
        const Tile& t = TileNear(world, at, dx, dy);
        return t.settler == 0 && t.object_number == 0;
    };
    // A part tile is cleared when the three tiles outside it are free.
    struct Outer {
        std::int32_t dx[3], dy[3];
    };
    static constexpr Outer kOuter[kDirectionCount] = {{{2, 2, 1}, {0, 1, -1}},      {{2, 2, 1}, {2, 1, 2}},
                                                      {{0, -1, 1}, {2, 1, 2}},      {{-2, -2, -1}, {0, -1, 1}},
                                                      {{-2, -2, -1}, {-2, -1, -2}}, {{0, -1, 1}, {-2, -2, -1}}};
    for (int d = 0; d < kDirectionCount; ++d) {
        if (isFree(kOuter[d].dx[0], kOuter[d].dy[0]) && isFree(kOuter[d].dx[1], kOuter[d].dy[1]) &&
            isFree(kOuter[d].dx[2], kOuter[d].dy[2])) {
            TileNear(world, at, kSixDx[d], kSixDy[d]).settler = 0;
        }
    }
    EnsureOnTile(w);
    const std::uint32_t path = FindPath(world, w.n);
    if (IsPlainStep(path)) {
        for (int d = 0; d < kDirectionCount; ++d) {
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
    const int here = TileOffset(s.x, s.y);
    int part = w.n;
    for (int d = 0; d < kDirectionCount; ++d) {
        part = world->settlers[part].saved_counter;  // the next part settler
        TileNear(world, here, kSixDx[d], kSixDy[d]).settler = static_cast<std::uint16_t>(part);
    }
    return w.again;
}

// Whether a ferry's way in direction d is crowded: a wedge of 7 rings
// ahead (one side: any settler; the other: settlers on water).
bool CrowdedAhead(CGameData* world, const Settler& s, int d) {
    bool crowded = false;
    for (int ring = 1; ring <= 7; ++ring) {
        int sx = s.x, sy = s.y;
        for (int i = ring; i != 0; --i) {
            sx = NeighbourX(sx, d);
            sy = NeighbourY(sy, d);
        }
        int px = sx, py = sy;
        const int side1 = (d + 4 - 2) % kDirectionCount;
        for (int i = ring + 1; i != 0; --i) {
            if (world->IsOnMap(px, py) && TileAt(world, px, py).settler != 0) {
                crowded = true;
            }
            px = NeighbourX(px, side1);
            py = NeighbourY(py, side1);
        }
        const int side2 = (d + 4) % kDirectionCount;
        px = sx;
        py = sy;
        for (int i = ring + 1; i != 0; --i) {
            if (world->IsOnMap(px, py)) {
                const Tile& t = TileAt(world, px, py);
                if ((t.terrain & kTerrainClassMask) == kTerrainClassWater && t.settler != 0) {
                    crowded = true;
                }
            }
            px = NeighbourX(px, side2);
            py = NeighbourY(py, side2);
        }
    }
    return crowded;
}

// The ship's path search with crowded directions closed (their tiles' areas cleared) is compared with a search without;
// returns the direction to take, kPathNoWay or a wait. Updates the disagreement count in ship_walk.
std::uint32_t ShipDecision(Walk& w, std::uint32_t first, std::uint32_t path) {
    Settler& s = w.s;
    const bool legJob = s.art != SettlerType::Ferry && IsShipLegJob(s.job);
    auto back = [&]() {
        return static_cast<std::uint32_t>(((s.ship_walk & kShipWalkDirection) + 3) % kDirectionCount);
    };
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
    const int c = PathDirection(first);
    const int left = c == 0 ? 3 : c - 1;  // (3: what the original's unsigned (0 - 1) % 6 gives)
    const int right = (c + 1) % kDirectionCount;
    if ((path == c || path == left || path == right) && path != back()) {
        agree();
        return path;
    }
    const std::uint32_t wait = (s.ship_walk & kShipWalkDirection) | kPathWait;
    disagree();
    return wait;
}

// Ferries, and trade ships while ship_walk != 255.
bool WalkShip(Walk& w) {
    CGameData* world = w.world;
    Settler& s = w.s;
    const int at = TileOffset(s.x, s.y);
    std::uint16_t savedAreas[kDirectionCount];
    for (int d = 0; d < kDirectionCount; ++d) {
        savedAreas[d] = TileNear(world, at, kSixDx[d], kSixDy[d]).area;
    }
    const std::uint32_t first = FindPath(world, w.n);
    for (int d = 0; d < kDirectionCount; ++d) {
        if (CrowdedAhead(world, s, d)) {
            const int nx = NeighbourX(s.x, d);
            const int ny = NeighbourY(s.y, d);
            TileAt(world, nx, ny).area = 0;
        }
    }
    EnsureOnTile(w);
    std::uint32_t path = FindPath(world, w.n);
    {
        const std::uint8_t count = s.ship_walk;
        const int direction = count & kShipWalkDirection;
        if ((direction == 6 || direction == 7) && count != kShipWalksLikeSettler) {
            DebugLog(texts::kIllegalWalkCount, count, w.n);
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
            w.again = true;
            SetJobNow(s, Job::UnitIdle);
            s.frame = 0;
        }
        wait = true;
    } else if (path == kPathNoWay) {
        wait = true;
    } else if (IsPlainStep(path)) {
        const int d = PathDirection(path);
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
        const int d = PathDirection(path);
        const int nx = NeighbourX(s.x, d);
        const int ny = NeighbourY(s.y, d);
        s.direction = d;
        Tile& next = TileAt(world, nx, ny);
        SwapPlaces(w, d, nx, ny, next, next.settler);
    }
    if (wait) {
        s.counter = kShipWaitTicks;
        StopFrames(s);
    }
    for (int d = 0; d < kDirectionCount; ++d) {
        TileNear(world, at, kSixDx[d], kSixDy[d]).area = savedAreas[d];
    }
    return w.again;
}

// Every other walker.
bool WalkOne(Walk& w) {
    CGameData* world = w.world;
    Settler& s = w.s;
    if (TileAt(world, s.x, s.y).settler != w.n) {
        DebugLog(texts::kNotThere, w.n, s.owner, static_cast<int>(s.art), static_cast<int>(s.job));
        TileAt(world, s.x, s.y).settler = static_cast<std::uint16_t>(w.n);
    }
    const std::uint32_t path = FindPath(world, w.n);
    if (path == kPathNoWay) {
        if (!IsShip(s.art)) {
            world->ResetSettlerToIdle(w.n);
        }
        return w.again;
    }
    if (IsPlainStep(path)) {
        const Tile& next = StepTo(w, PathDirection(path));
        // Carriers with goods wear paths three times as fast as other civilians.
        int traffic = 0;
        if (s.job == Job::CarrierWalkToBuilding || s.job == Job::CarrierWalkToTargetPile) {
            traffic = 3;
        } else if (ClassOf(s) == SettlerClass::Civilian) {
            traffic = 1;
        }
        for (; traffic > 0; --traffic) {
            world->AddTileTraffic(s.x, s.y);
        }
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
    const int d = PathDirection(path);
    const int nx = NeighbourX(s.x, d);
    const int ny = NeighbourY(s.y, d);
    s.direction = d;
    Tile& next = TileAt(world, nx, ny);
    const int other = next.settler;
    const Settler& blocker = world->settlers[other];
    if (ClassOf(blocker) == SettlerClass::Civilian && blocker.job != Job::WalkToOwnArea &&
        blocker.job != Job::SeekOwnArea) {
        const Tile& here = TileAt(world, s.x, s.y);
        if (here.owner != blocker.owner) {
            DebugLog(texts::kIllegalSwap, here.owner, blocker.owner, here.area, next.area);
            s.counter = 0;
            world->ResetSettlerToIdle(other);
            return w.again;
        }
    }
    Settler& o = SwapPlaces(w, d, nx, ny, next, other);
    // An idle settler pushed aside starts stepping aside (job 1 -> 2, 55 -> 53).
    if (CGameData::IsIdleJob(o.job)) {
        o.target_x = o.x;
        o.target_y = o.y;
        o.job = CGameData::JobToMakeRoom(o.job);
    }
    return w.again;
}

bool WalkStep(Walk& w) {
    CGameData* world = w.world;
    Settler& s = w.s;
    const auto size = static_cast<int>(world->map_size);
    if (s.target_x >= size || s.target_y >= size) {
        DebugLog(texts::kSpotOutOfMap);
        DebugLog(texts::kFiveNumbers, s.target_x, s.target_y, static_cast<int>(s.art), static_cast<int>(s.job), w.n);
    }
    if (s.art == SettlerType::Catapult) {
        return WalkSevenTileUnit(w);
    }
    if (s.art == SettlerType::Ferry || (s.art == SettlerType::TradeShip && s.ship_walk != kShipWalksLikeSettler)) {
        return WalkShip(w);
    }
    return WalkOne(w);
}

// Whether a guarding soldier (job GuardBuilding) stands within 7 tiles of (x, y).
bool Guarded(CGameData* world, int x, int y) {
    for (int j = 0; world->offsets[j].distance < 7; ++j) {
        const auto [qx, qy] = TileAround(world, x, y, j);
        if (!world->IsOnMap(qx, qy)) {
            continue;
        }
        const int guard = TileAt(world, qx, qy).settler;
        if (guard != 0 && ClassOf(world->settlers[guard]) != SettlerClass::Civilian &&
            world->settlers[guard].job == Job::GuardBuilding) {
            return true;
        }
    }
    return false;
}

// A random value below `limit` from a 16-bit roll.
int Scale(int roll, int limit) { return (roll * limit) >> 16; }

// A soldier (state kWalkStateShoot) at its post looks for something to shoot
// at around (path_cache[2], [3]). Returns whether it shot.
bool SoldierShoot(Walk& w) {
    CGameData* world = w.world;
    Settler& s = w.s;
    const int cx = s.path_cache[2], cy = s.path_cache[3];
    DebugLog(texts::kSearchTarget, cx, cy);
    TimerType hit = TimerType::Free;  // Free: nothing found
    int target = 0;                   // its record number
    int tx = 0, ty = 0;
    // The building tile looked at last (see the known difference above).
    int lastBuilding = 0;
    const layout::Player& me = world->players[s.owner];
    const bool amazon = me.race == Race::Amazon;
    for (int i = 0; world->offsets[i].distance < 5 && hit == TimerType::Free; ++i) {
        const auto [px, py] = TileAround(world, cx, cy, i);
        if (!world->IsOnMap(px, py)) {
            continue;
        }
        const Tile& t = TileAt(world, px, py);
        if ((t.flags & layout::kTileHasBuilding) != 0) {
            const int number = t.object_number;
            lastBuilding = number;
            const layout::Building& b = world->buildings[number];
            if (world->players[b.owner].team == me.team) {
                continue;
            }
            // Amazons shoot at every building, the others at military ones.
            if (!IsMilitary(b.art) && !amazon) {
                continue;
            }
            if (Guarded(world, px, py)) {
                continue;
            }
            tx = b.x;
            ty = b.y;
            DebugLog(texts::kAttackBuilding);
            hit = TimerType::BuildingHit;
            target = number;
        } else if (t.settler != 0) {
            const int number = t.settler;
            const Settler& o = world->settlers[number];
            if (world->players[o.owner].team == me.team) {
                continue;
            }
            if (o.art == SettlerType::Catapult) {
                tx = o.x;
                ty = o.y;
                DebugLog(texts::kAttackCatapult);
                hit = TimerType::CatapultHit;
                target = number;
            } else if (IsShip(o.art) && o.job != Job::ShipBeingBuilt) {
                hit = TimerType::ShipHit;
                target = number;
                tx = o.x;
                ty = o.y;
            }
        }
    }
    if (hit == TimerType::Free) {
        return false;
    }
    // Shoot only at targets out of reach on foot.
    const int minimumRange = amazon ? 3 : 10;
    if (TileDistance(s.x, s.y, tx, ty) < minimumRange) {
        return false;
    }
    if (!amazon) {
        --s.ammunition;
    }
    // The damage: a random share of the shots per race hits at all (rolls are 0..65535; the order of the Random calls
    // matters).
    int damage = 0;
    auto roll = [&]() { return world->Random() & 0xffff; };
    switch (me.race) {
    case Race::Roman: damage = roll() > 32000 ? Scale(roll(), 60) + 60 : 0; break;
    case Race::Egyptian: damage = roll() > 20000 ? Scale(roll(), 80) + 80 : 0; break;
    case Race::Asian: damage = roll() > 15000 ? Scale(roll(), 100) + 100 : 0; break;
    case Race::Amazon: damage = roll() > 20000 ? world->buildings[lastBuilding].hit_points + 1 : 0; break;
    default: break;
    }
    if (damage == 0) {
        // Aim a little off: one of the offsets 36..98 (rings 3..5).
        const TilePosition beside = TileAround(world, tx, ty, Scale(roll(), 63) + 36);
        if (world->IsOnMap(beside.x, beside.y)) {
            tx = beside.x;
            ty = beside.y;
        }
    }
    s.counter = static_cast<std::uint16_t>(static_cast<std::uint16_t>(g_raceShotTime[Value(me.race)]) - 1);
    // Bit 15 on top of the direction: unknown, probably "shooting".
    s.direction = DirectionFromDelta(tx - s.x, ty - s.y) + 0x8000;
    s.job = Job::Shoot;
    if (amazon) {
        s.ammunition = 6;
    }
    const std::uint32_t shotTicks =
        world->map_effects.SpawnShot(g_gameTick, me.race, EffectPlaceOf(world, s.x, s.y), EffectPlaceOf(world, tx, ty));
    world->AddTimer(hit, shotTicks, {target, damage});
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
    int ship = 0, bx = 0, by = 0, side = 0;
    for (int i = 0; world->offsets[i].distance < 15 && !found; ++i) {
        const auto [px, py] = TileAround(world, s.x, s.y, i);
        if (!world->IsOnMap(px, py)) {
            continue;
        }
        ship = TileAt(world, px, py).settler;
        if (ship == 0) {
            continue;
        }
        const Settler& boat = world->settlers[ship];
        if (boat.art != SettlerType::Ferry || boat.job == Job::ShipBeingBuilt ||
            !OnSameTeam(world, boat.owner, s.owner)) {
            continue;
        }
        const std::uint8_t water = TileAt(world, boat.x, boat.y).terrain;
        if (water != kTerrainWater5 && water != kTerrainWater6) {
            continue;
        }
        if (boat.passengers >= g_raceShipCapacity[Value(world->players[boat.owner].race)]) {
            continue;
        }
        // Rays in the six directions, up to eight tiles from the ferry.
        int xs[kDirectionCount], ys[kDirectionCount];
        for (int d = 0; d < kDirectionCount; ++d) {
            xs[d] = boat.x;
            ys[d] = boat.y;
        }
        for (int ring = 0; ring < 8 && !found; ++ring) {
            for (int d = 0; d < kDirectionCount; ++d) {
                xs[d] = NeighbourX(xs[d], d);
                ys[d] = NeighbourY(ys[d], d);
                if (world->IsOnMap(xs[d], ys[d])) {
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
    Unlink(world->settlers, world->players[s.owner].settler_lists[Value(s.art)], s);
    world->RemoveSettlerFromLists(w.n);
    ++boat.passengers;
    s.next = boat.next;
    boat.next = static_cast<std::uint16_t>(w.n);
    TileAt(world, s.x, s.y).settler = 0;
    s.walk_state = 0;
    SetJobNow(s, Job::OnBoard);
    return true;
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
    const int at = TileOffset(s.x, s.y);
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

// Jobs UnitWalk and UnitWalkCountdown at their target: the walk states, then
// pioneers and geologists, then the path cache.
bool ArriveWaiting(Walk& w) {
    CGameData* world = w.world;
    Settler& s = w.s;
    bool handled = false;
    const std::uint8_t state = s.walk_state;
    const bool thief = s.art == SettlerType::Thief;
    if (state == kWalkStateThiefBack && thief) {
        SetJobNow(s, Job::UnitIdle);
        w.again = true;
        handled = true;
    } else if (state == kWalkStateThiefStole && thief) {
        world->SetSettlerTarget(w.n, s.path_cache[0], s.path_cache[1]);
        s.counter = 0;
        s.job = Job::UnitWalk;
        s.walk_state = kWalkStateThiefBack;
        handled = true;
    } else if (state == kWalkStateThiefArrived && thief) {
        SetJobNow(s, Job::ThiefChoosePile);
        handled = true;
    } else if (state == kWalkStateShoot && s.ammunition != 0 && s.path_cache[4] == kNearMark &&
               TileDistance(s.x, s.y, s.path_cache[2], s.path_cache[3]) < s.path_cache[5]) {
        handled = SoldierShoot(w);
    } else if (state == kWalkStateBoardShip && IsLandUnit(s.art)) {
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
    return true;
}

// WalkToOwnArea: a unit reaches the area it was sent to; outside its own
// area it loses 2 health per try, and dies below 3.
bool ArriveSoldierAtArea(Walk& w) {
    CGameData* world = w.world;
    Settler& s = w.s;
    const int x = s.x, y = s.y;
    const int area = TileAt(world, x, y).area;
    if (area != 0 && area < layout::kTileAreaWater) {
        if (world->areas[area].player == s.owner) {
            world->ClearSettlerJob(w.n);
            s.counter = 0;
            return w.again;
        }
        if (s.health < 3) {
            world->map_effects.SpawnDyingUnit(g_gameTick, EffectPlaceOf(world, x, y), g_playerColourIndex[s.owner],
                                              s.race);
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
bool ArriveShipLeg(Walk& w, Job stop, Same same) {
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

bool MoveIntoBuilding(Walk& w, Job job, int animation) {
    w.world->MoveSettlerIntoBuilding(w.n);
    w.s.job = job;
    w.world->SetSettlerAnimation(w.n, animation);
    return w.again;
}

// The walking job's next step at the target.
bool Arrive(Walk& w) {
    Settler& s = w.s;
    auto next = [&](Job job) {
        SetJobNow(s, job);
        return w.again;
    };
    auto sameRegion = [](const Tile& a, const Tile& b) { return a.walk_region == b.walk_region; };
    auto sameArea = [](const Tile& a, const Tile& b) { return a.area == b.area; };
    switch (s.job) {
    case Job::StepAside: SetJobNow(s, Job::Nothing); return true;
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
    case Job::OnBoard: s.counter = 0; return w.again;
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

// 0x500860: One step of a walking settler: it moves a tile towards its target (finding the way, waiting for or swapping
// with settlers in the way), or, when it has arrived, goes on with the next part of its job (soldiers look for targets
// to shoot at, settlers board ships, ships follow their waypoints).
bool CGameData::WalkSettler(int settler) {
    Settler& s = settlers[settler];
    Walk w{this, settler, s};
    const int frames = s.art == SettlerType::Catapult ? kCatapultWalkFrames : kWalkFrames;
    s.frame = static_cast<std::uint8_t>((s.frame + s.step_time) % frames);
    if (s.x != s.target_x || s.y != s.target_y) {
        if (s.path_cache[4] != kNearMark ||
            TileDistance(s.x, s.y, s.path_cache[2], s.path_cache[3]) >= s.path_cache[5]) {
            return WalkStep(w);
        }
    }
    s.frame = 0;
    return Arrive(w);
}

S3RE_METHOD(0x00500860, CGameData::WalkSettler);

}  // namespace s3re::game

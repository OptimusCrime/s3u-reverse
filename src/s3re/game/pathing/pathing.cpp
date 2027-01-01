// The pathfinder. FindPath is called for one settler and returns the direction of its next step. Its assertions throw.
//
// A settler walks in straight legs: PlanLine draws a line from the target back to the settler and, where an obstacle is in
// the way, aims at a point beside it instead. The end of the leg is the settler's waypoint. WalkLine makes the steps, by the
// cost of the terrain; where a step is blocked, StartEdgeWalk and FollowEdge lead a few tiles round the obstacle. What the
// settler is doing is kept in Settler::path_mode.
//
// Directions are the six neighbours of a tile: 0 (+1, 0), 1 (+1, +1), 2 (0, +1), 3 (-1, 0), 4 (-1, -1), 5 (0, -1).

#include "game/pathing/pathing.h"

#include "game/debug_log.h"
#include "game/enums/terrain.h"
#include "game/enums/directions.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/world.h"
#include "registration.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>

namespace s3re::game {

namespace {

using layout::Settler;
using layout::Tile;

// The tile costs' "impassable" (TileCost and friends): above every
// terrain cost.
constexpr std::int32_t kBlocked = 0x10000;

// What the helpers return to their callers inside the pathfinder (the
// directions 0..5 in the low bits, as FindPath's own result, pathing.h).
constexpr std::uint32_t kNoStep = kPathNoWay;  // 0xff: no direction this round
constexpr std::uint32_t kStepBlocked = 0x20;   // every way is blocked for good
constexpr std::uint32_t kStepRandom = 0x40;    // ResolveBlocker: a random free direction instead
// ChooseSextant: the target is within kNearSteps; the sextant is in the low
// five bits.
constexpr std::uint32_t kTargetNear = 0x20;
constexpr std::int32_t kNearSteps = 3;
// ChooseStepByCost: a best score this high means blocked.
constexpr std::int32_t kHopelessScore = 0xf000;

// StepOut's results.
constexpr std::uint32_t kStepOutFree = 0;
constexpr std::uint32_t kStepOutBlocked = 0x20;
constexpr std::uint32_t kStepOutOffMap = 0xff;
// CompareEdges' results: which hand reached StepOut's free tile first.
constexpr std::uint32_t kEdgeRightHand = 0;
constexpr std::uint32_t kEdgeLeftHand = 1;  // becomes the settler's kPathEdgeLeft
constexpr std::uint32_t kEdgeNone = 0x20;
constexpr std::uint32_t kEdgeUndecided = 0xff;
constexpr std::int32_t kEdgeSteps = 4;  // steps each walker takes at most

// TraceLine: the line from the target to the settler hits an obstacle.
constexpr std::uint32_t kTraceClear = 0;
constexpr std::uint32_t kTraceHit = 0x20;
// FollowRightWall's results, and its walkers' states.
constexpr std::uint32_t kWallNone = 0;
constexpr std::uint32_t kWallDirect = 0x20;  // a walker reached the trace point in the first round
constexpr std::uint32_t kWallDetour = 0x40;  // the target is now a point beside the obstacle
constexpr std::uint32_t kWallFailed = 0x80;  // both walks failed (also: the right-hand walker is stuck)
constexpr std::uint32_t kWallLeftStuck = 0x81;
constexpr std::uint32_t kWallBothStuck = 0x82;
constexpr std::int32_t kWallWalkSteps = 10000;
// PlanLine: no straight leg was found; FindPath gives up.
constexpr std::uint32_t kPlanGaveUp = 0x40;
// PlanLine's rounds: with a free target tile at most 32, then 256 without.
constexpr std::int32_t kPlanRoundsFreeTarget = 32;
constexpr std::int32_t kPlanRounds = 256;
// ResolveBlocker follows a queue of waiting settlers at most this far.
constexpr std::int32_t kMaxQueue = 20000;

// Settler::path_mode: the top two bits count the legs PlanLine still plans
// without a detour around obstacles (3 after a restart).
constexpr std::uint8_t kPathRetries = 0xc0;
constexpr std::uint8_t kPathOneRetry = 0x40;
// Start over: plan a new leg, three retries.
constexpr std::uint8_t kPathRestart = kPathRetries | layout::kPathPlanLine;
// Keep the retries and switch to `mode`.
std::uint8_t SwitchPathMode(std::uint8_t pathMode, std::uint8_t mode) {
    return static_cast<std::uint8_t>((pathMode & (kPathRetries | mode)) | mode);
}

// The progress phases (g_pathPhase, pathing.h).
constexpr std::uint32_t kPhaseFindPath = 1;
constexpr std::uint32_t kPhaseWalkLine = 2;
constexpr std::uint32_t kPhaseChooseSextant = 3;
constexpr std::uint32_t kPhaseChooseStepByCost = 4;
constexpr std::uint32_t kPhaseTryStep = 5;
constexpr std::uint32_t kPhaseStartEdgeWalk = 6;
constexpr std::uint32_t kPhaseFollowEdge = 8;
constexpr std::uint32_t kPhasePlanLine = 10;         // also when SetupLineStep, TraceLine and FollowRightWall end
constexpr std::uint32_t kPhaseSetupLineStep = 100;   // 0x64
constexpr std::uint32_t kPhaseTraceLine = 101;       // 0x65
constexpr std::uint32_t kPhaseTraceBehind = 102;     // 0x66: past the obstacle
constexpr std::uint32_t kPhaseWallFirstRound = 103;  // 0x67
constexpr std::uint32_t kPhaseWallWalk = 104;        // 0x68

// The assertions' line numbers in Pathing.cpp.
constexpr std::uint32_t kLineTileCost = 1033;          // 0x409
constexpr std::uint32_t kLineSectorTileCost = 1062;    // 0x426
constexpr std::uint32_t kLineFreeTileCost = 1097;      // 0x449
constexpr std::uint32_t kLineDirectionOfDelta = 1171;  // 0x493
constexpr std::uint32_t kLineDistanceAlong = 1814;     // 0x716
constexpr std::uint32_t kLineAngle = 1900;             // 0x76c
constexpr std::uint32_t kLineChooseSextant = 320;      // 0x140

// Angle's units: 0x20000 per quarter turn.
constexpr std::int32_t kQuarterTurn = 0x20000;
constexpr std::int32_t kFullTurn = 4 * kQuarterTurn;
constexpr std::int32_t kNoAngle = 0x7fffffff;  // TrackAngle: no angle seen yet

// 16.16 fixed point (SetupLineStep, TraceLine).
constexpr std::int32_t kFixedOne = 0x10000;
constexpr std::uint32_t kFixedHalf = 0x8000;

// The region a path must stay in (CGameData::SettlerGroup).
constexpr std::uint32_t kSectorArea = 1;
constexpr std::uint32_t kSectorWalkRegion = 2;
constexpr std::uint32_t kSectorWideRegion = 3;

// The search for one step of one settler.
class Pathfinder {
public:
    Pathfinder(CGameData* game, std::uint32_t settlerNumber);
    std::uint32_t Run();

private:
    std::int32_t SectorTileCost(std::int32_t tx, std::int32_t ty) const;
    std::int32_t FreeTileCost(std::int32_t tx, std::int32_t ty) const;
    bool InSector(const Tile& tile, std::uint32_t assertionLine) const;
    bool CanEnter(std::int32_t tx, std::int32_t ty, bool needEmpty, bool blockBusy) const;
    bool CanStep(std::int32_t fromX, std::int32_t fromY, std::int32_t direction, bool needEmpty,
                 bool blockBusy = true) const;
    std::int32_t FirstFreeDirection(std::int32_t fromX, std::int32_t fromY, std::int32_t direction, bool down,
                                    bool blockBusy) const;
    std::int32_t DistanceAlong(std::int32_t a, std::int32_t b) const;
    std::int32_t TrackAngle(std::int32_t toX, std::int32_t toY, std::int32_t& last, std::int32_t& turns) const;

    std::uint32_t ChooseSextant();
    void SetAxes(std::int32_t ax, std::int32_t bx, std::int32_t ay, std::int32_t by);
    void AdvanceTurn(int steps);
    std::uint32_t ChooseStepByCost();
    std::uint32_t TryStep();
    std::uint32_t ResolveBlocker(std::uint32_t direction);
    std::uint32_t WalkLine();

    std::uint32_t StepOut();
    std::uint32_t CompareEdges();
    std::uint32_t StartEdgeWalk();
    std::uint32_t FollowEdge();

    void SetupLineStep();
    void AdvanceTrace(std::int32_t& px, std::int32_t& py);
    std::uint32_t TraceLine();
    std::uint32_t FollowRightWall();
    std::uint32_t PlanLine();

    void SetPhase(std::uint32_t phase) const { g_pathPhase = (sector_type << 8) | phase | (area << 16); }
    Tile& TileAt(std::int32_t tx, std::int32_t ty) const {
        return TileAtOffset(world, TileOffset(static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty)));
    }

    CGameData* const world;
    const std::uint32_t number;
    Settler& settler;
    const std::int32_t x, y;  // the settler's position

    // The regions of its tile, and which of them the path must stay in.
    const std::uint32_t walk_region;
    const std::uint32_t area;
    const std::uint32_t wide_region;
    const std::uint32_t sector_type;

    std::int32_t dx = 0, dy = 0;  // from the settler to the waypoint; in PlanLine from the target to the settler
    std::int32_t abs_dx = 0, abs_dy = 0;
    // (dx, dy) = along_a * axis A + along_b * axis B, for the two neighbour directions (axis A, axis B) of the sextant it
    // lies in; both >= 0.
    std::int32_t along_a = 0, along_b = 0;
    std::int32_t axis_a_x = 0xff, axis_b_x = 0xff;
    std::int32_t axis_a_y = 0xff, axis_b_y = 0xff;
    std::int32_t sextant = 0xff;  // the direction of axis B; axis A is the next one
    // The settler's direction, kNoDirection if it has none; ChooseSextant counts it from the sextant.
    std::int32_t turn;
    const std::int32_t turn_cost;  // what a change of direction costs this type of settler (1 or 2)
    std::int32_t chosen = 0xff;    // the direction picked by TryStep

    std::int32_t probe_x = 0, probe_y = 0;  // reached by StepOut

    std::int32_t target_x = 0, target_y = 0;  // where PlanLine aims
    bool target_free = false;                 // the target tile can be entered
    // In 16.16: the steps along the line, which alternate; where TraceLine starts from (the centre of the target tile, later a
    // point behind an obstacle); the last free point before the obstacle.
    std::int32_t step_a_x = 0, step_a_y = 0;
    std::int32_t step_b_x = 0, step_b_y = 0;
    bool next_step_b = false;
    std::int32_t trace_x = 0, trace_y = 0;
    std::int32_t hit_x = 0, hit_y = 0;
    std::int32_t hit_direction = 0;  // of the blocked step
    std::int32_t angle_base = 0;     // subtracted from Angle() by TrackAngle
};

// The settler record `number` (not range-checked).
Settler& SettlerAt(CGameData* world, std::uint32_t number) { return *(world->settlers + number); }

constexpr auto kDirections = static_cast<std::int32_t>(kDirectionCount);
constexpr std::int32_t kNoDirection = 1000;

// The directions beside one.
std::int32_t NextDirection(std::int32_t direction) { return direction + 1 == kDirections ? 0 : direction + 1; }
std::int32_t PreviousDirection(std::int32_t direction) { return direction == 0 ? kDirections - 1 : direction - 1; }

// The neighbour of (x, y) in `direction` (not checked).
std::int32_t StepX(std::int32_t x, std::int32_t direction) { return x + g_directionDx[direction]; }
std::int32_t StepY(std::int32_t y, std::int32_t direction) { return y + g_directionDy[direction]; }

bool SameRegion(std::uint32_t sectorType, const Tile& a, const Tile& b) {
    switch (sectorType) {
    case kSectorArea: return a.area == b.area;
    case kSectorWalkRegion: return a.walk_region == b.walk_region;
    case kSectorWideRegion: return a.wide_region == b.wide_region;
    default: return false;
    }
}

// One counted step along the edge is done; after the last one the settler
// walks towards its waypoint again.
void FinishEdgeStep(Settler& settler) {
    if (--settler.path_steps == 0) {
        settler.path_mode = SwitchPathMode(settler.path_mode, layout::kPathWalkLine);
    }
}

// part / whole in 16.16.
std::int32_t Fraction(const CGameData* world, std::int32_t part, std::int32_t whole) {
    return world->reciprocal[whole] * part;  // (The index is not checked.)
}

// Whether the tile lies in the region the path must stay in.
bool Pathfinder::InSector(const Tile& tile, std::uint32_t assertionLine) const {
    switch (sector_type) {
    case kSectorArea: return tile.area == area;
    case kSectorWalkRegion: return tile.walk_region == walk_region;
    case kSectorWideRegion: return tile.wide_region == wide_region;
    default:
        Win32_ThrowAssertmentFailed(texts::kUnsupportedSectorType, texts::kPathingFile, assertionLine);
        return false;
    }
}

// 0x4a36a0: Whether the settler may step on a tile: it lies in its region, holds no settler (needEmpty) or at least none that
// stays where it is (blockBusy). (The original could return the terrain's cost too; nothing asked for it.)
bool Pathfinder::CanEnter(std::int32_t tx, std::int32_t ty, bool needEmpty, bool blockBusy) const {
    const Tile& tile = TileAt(tx, ty);
    if (!InSector(tile, kLineTileCost)) {
        return false;
    }
    if (tile.settler == 0) {
        return true;
    }
    return !needEmpty && !(blockBusy && CGameData::IsStationaryJob(SettlerAt(world, tile.settler).job));
}

// The same for the neighbour in a direction.
bool Pathfinder::CanStep(std::int32_t fromX, std::int32_t fromY, std::int32_t direction, bool needEmpty,
                         bool blockBusy) const {
    return CanEnter(StepX(fromX, direction), StepY(fromY, direction), needEmpty, blockBusy);
}

// The first neighbour that can be entered, starting at `direction` and turning down (clockwise, "right wall") or up; -1 if
// none of the six.
std::int32_t Pathfinder::FirstFreeDirection(std::int32_t fromX, std::int32_t fromY, std::int32_t direction, bool down,
                                            bool blockBusy) const {
    for (int tries = 0; tries < kDirections; ++tries) {
        if (CanStep(fromX, fromY, direction, false, blockBusy)) {
            return direction;
        }
        direction = down ? PreviousDirection(direction) : NextDirection(direction);
    }
    return -1;
}

// 0x4a3870: The cost of a tile's terrain, kBlocked outside the settler's region.
std::int32_t Pathfinder::SectorTileCost(std::int32_t tx, std::int32_t ty) const {
    const Tile& tile = TileAt(tx, ty);
    return InSector(tile, kLineSectorTileCost) ? g_terrainCost[tile.terrain] : kBlocked;
}

// 0x4a3940: The same, but a tile with a settler on it is blocked too.
std::int32_t Pathfinder::FreeTileCost(std::int32_t tx, std::int32_t ty) const {
    const Tile& tile = TileAt(tx, ty);
    return InSector(tile, kLineFreeTileCost) && tile.settler == 0 ? g_terrainCost[tile.terrain] : kBlocked;
}

// 0x4a3a40: The hexagonal direction (0..5) in which an offset (dx, dy) lies.
std::int32_t DirectionOfDelta(std::int32_t dx, std::int32_t dy) {
    if (dx > 0) {
        if (dy >= 0) {
            return dx <= dy ? 1 : 0;
        }
    } else if (dy > 0) {
        return 2;
    }
    if (dx < 0) {
        if (dy <= 0) {
            return dx >= dy ? 4 : 3;
        }
    } else if (dy < 0) {
        return 5;
    }
    Win32_ThrowAssertmentFailed(texts::kShouldManage, texts::kPathingFile, kLineDirectionOfDelta);
    return 0xff;  // not reached
}

// 0x4a4b00: The direction number of a single step to a neighbouring tile.
std::int32_t DirectionOfStep(std::int32_t dx, std::int32_t dy) {
    std::int32_t direction = dy != 0 ? 1 : 0;
    if (dx == 0) {
        ++direction;
        if (dy == -1) {
            direction += 3;
        }
    } else if (dx == -1) {
        direction += 3;
    }
    return direction;
}

// 0x4a4860: How far an offset reaches in the direction the line is heading (the hexagonal distance within the sextant).
std::int32_t Pathfinder::DistanceAlong(std::int32_t a, std::int32_t b) const {
    switch (sextant) {
    case 0:
    case 1: return std::max(a, b);
    case 2: return b - a;
    case 3:
    case 4: return std::max(-a, -b);
    case 5: return a - b;
    default: Win32_ThrowAssertmentFailed(texts::kInvalidArea, texts::kPathingFile, kLineDistanceAlong); return a;
    }
}

// 0x4a49d0: A cheap angle of the offset (dx, dy), 0 .. kFullTurn, used when the pathfinder follows a wall around an obstacle:
// per quadrant its base plus or minus the smaller part as a fraction of the larger one (from a table of 0x10000 / i).
std::int32_t Angle(const CGameData* world, std::int32_t dx, std::int32_t dy) {
    const std::int32_t ax = std::abs(dx);
    const std::int32_t ay = std::abs(dy);
    if (dx >= 0 && dy < 0) {
        return ay > ax ? Fraction(world, ax, ay) : kQuarterTurn - Fraction(world, ay, ax);
    }
    if (dx > 0 && dy >= 0) {
        return ax > ay ? kQuarterTurn + Fraction(world, ay, ax) : 2 * kQuarterTurn - Fraction(world, ax, ay);
    }
    if (dy > 0) {
        return ay > ax ? 2 * kQuarterTurn + Fraction(world, ax, ay) : 3 * kQuarterTurn - Fraction(world, ay, ax);
    }
    if (dx < 0) {
        return ax > ay ? 3 * kQuarterTurn + Fraction(world, ay, ax) : kFullTurn - Fraction(world, ax, ay);
    }
    Win32_ThrowAssertmentFailed(texts::kInvalidAngle, texts::kPathingFile, kLineAngle);
    return 0;
}

// 0x4a48f0: Follows the angle to a point while walking around an obstacle, counting whole turns, so that the pathfinder
// notices when it has circled the obstacle.
std::int32_t Pathfinder::TrackAngle(std::int32_t toX, std::int32_t toY, std::int32_t& last, std::int32_t& turns) const {
    std::int32_t angle = Angle(world, toX, toY) - angle_base;
    if (angle < 0) {
        angle += kFullTurn;
    }
    // Crossing the zero line between 1.5 and 2.5 quarter turns either side counts a whole turn.
    constexpr std::int32_t kLow = 3 * kQuarterTurn / 2;
    constexpr std::int32_t kHigh = 5 * kQuarterTurn / 2;
    if (last != kNoAngle) {
        if (last < kLow && angle > kHigh) {
            turns -= kFullTurn;
        } else if (last > kHigh && angle < kLow) {
            turns += kFullTurn;
        }
    }
    last = angle;
    return turns + angle;
}

// Counts the turn on, wrapping only at exactly 6: "no direction" stays far off.
void Pathfinder::AdvanceTurn(int steps) {
    for (int i = 0; i < steps; ++i) {
        turn = NextDirection(turn);
    }
}

void Pathfinder::SetAxes(std::int32_t ax, std::int32_t bx, std::int32_t ay, std::int32_t by) {
    axis_a_x = ax;
    axis_b_x = bx;
    axis_a_y = ay;
    axis_b_y = by;
}

// 0x4a23e0: Splits the way to the waypoint into the two neighbour directions that span it (the sextant, returned), with
// kTargetNear when it is close.
std::uint32_t Pathfinder::ChooseSextant() {
    SetPhase(kPhaseChooseSextant);
    bool near = false;
    if (dx > 0 && dy >= 0) {
        if (dx > dy) {
            sextant = 0;
            along_a = dy;
            along_b = dx - dy;
            SetAxes(1, 1, 1, 0);
            AdvanceTurn(5);
        } else {
            sextant = 1;
            along_a = dy - dx;
            along_b = dx;
            SetAxes(0, 1, 1, 1);
            AdvanceTurn(4);
        }
        near = dx < kNearSteps && dy < kNearSteps;
    } else if (dx <= 0 && dy > 0) {
        sextant = 2;
        along_a = -dx;
        along_b = dy;
        SetAxes(-1, 0, 0, 1);
        AdvanceTurn(3);
        near = dy - dx < kNearSteps;
    } else if (dx < 0 && dy <= 0) {
        if (dx < dy) {
            sextant = 3;
            along_a = -dy;
            along_b = dy - dx;
            SetAxes(-1, -1, -1, 0);
            AdvanceTurn(2);
        } else {
            sextant = 4;
            along_a = dx - dy;
            along_b = -dx;
            SetAxes(0, -1, -1, -1);
            AdvanceTurn(1);
        }
        // (Here one of the two is enough, unlike in the opposite sextants.)
        near = abs_dx < kNearSteps || abs_dy < kNearSteps;
    } else if (dx >= 0 && dy < 0) {
        sextant = 5;
        along_a = dx;
        along_b = -dy;
        SetAxes(1, 0, 0, -1);
        near = dx - dy < kNearSteps;
    } else {
        Win32_ThrowAssertmentFailed(texts::kShouldManage, texts::kPathingFile, kLineChooseSextant);
    }
    SetPhase(kPhaseFindPath);
    return static_cast<std::uint32_t>(sextant) | (near ? kTargetNear : 0);
}

// 0x4a3d30: Prepares the two steps (16.16) that alternate along the line: a whole one along the longer axis, and the share of
// the shorter one that belongs to it.
void Pathfinder::SetupLineStep() {
    SetPhase(kPhaseSetupLineStep);
    next_step_b = false;
    if (along_a > along_b) {
        const std::int32_t share = along_b * kFixedOne / along_a;
        step_a_x = axis_a_x * kFixedOne;
        step_a_y = axis_a_y * kFixedOne;
        step_b_x = axis_b_x * share;
        step_b_y = axis_b_y * share;
    } else {
        const std::int32_t share = along_a * kFixedOne / along_b;
        step_a_x = axis_b_x * kFixedOne;
        step_a_y = axis_b_y * kFixedOne;
        step_b_x = axis_a_x * share;
        step_b_y = axis_a_y * share;
    }
    SetPhase(kPhasePlanLine);
}

// 0x4a2ec0: Checks whether the settler can get past an obstacle: steps out up to two tiles in the current sextant's
// direction and reports whether one of them is passable (0), all are blocked (0x20) or the walk left the map (0xff;
// then a passable tile still gives 0).
std::uint32_t Pathfinder::StepOut() {
    const std::int32_t direction = sextant;
    std::uint32_t result = kStepOutBlocked;
    probe_x = x;
    probe_y = y;
    std::int32_t count = 0;
    do {
        probe_x = StepX(probe_x, direction);
        probe_y = StepY(probe_y, direction);
        const auto mapSize = static_cast<std::int32_t>(world->map_size);
        if (probe_x < 0 || probe_x >= mapSize || probe_y < 0 || probe_y >= mapSize) {
            result = kStepOutOffMap;
        }
        if (CanEnter(probe_x, probe_y, false, true)) {
            result = kStepOutFree;
        }
        ++count;
    } while (count < 2 && result == kStepOutBlocked);
    return result;
}

// 0x4a2f70: Walks around the obstacle in front of the settler along both of its edges at once (left and right hand), at
// most four steps each, to see which side reaches the free tile found by StepOut first; remembers the side and the
// number of steps in the settler.
std::uint32_t Pathfinder::CompareEdges() {
    std::int32_t count = 0;
    std::uint32_t result = kEdgeUndecided;
    std::int32_t leftX = x, leftY = y;
    std::int32_t rightX = x, rightY = y;
    std::int32_t left = PreviousDirection(chosen);
    std::int32_t right = NextDirection(chosen);
    while (count < kEdgeSteps) {
        // Left hand: the first free direction, turning clockwise.
        std::int32_t direction = FirstFreeDirection(leftX, leftY, left, true, true);
        left = direction;
        if (direction == -1) {
            count = kEdgeSteps;
        } else {
            leftX = StepX(leftX, direction);
            leftY = StepY(leftY, direction);
            left = NextDirection(direction);
            if (leftX == probe_x && leftY == probe_y) {
                result = kEdgeLeftHand;
            } else {
                // Right hand, turning the other way.
                direction = FirstFreeDirection(rightX, rightY, right, false, true);
                right = direction;
                if (direction == -1) {
                    count = kEdgeSteps;
                } else {
                    rightX = StepX(rightX, direction);
                    rightY = StepY(rightY, direction);
                    right = PreviousDirection(direction);
                    if (rightX == probe_x && rightY == probe_y) {
                        result = kEdgeRightHand;
                    }
                }
            }
            ++count;
        }
        if (result != kEdgeUndecided) {
            break;
        }
    }
    if (count == kEdgeSteps) {
        result = kEdgeNone;
    }
    settler.path_direction = static_cast<std::uint8_t>(chosen);
    settler.path_steps = static_cast<std::uint8_t>(count - 1 < 0 ? 0 : count - 1);
    return result;
}

// 0x4a2e20: The settler is blocked: checks whether it can get past the obstacle and, if so, starts walking along the
// obstacle's edge on the shorter side; otherwise gives up and plans a new line.
std::uint32_t Pathfinder::StartEdgeWalk() {
    SetPhase(kPhaseStartEdgeWalk);
    if (StepOut() != kStepOutFree) {
        settler.path_mode = kPathRestart;
    } else {
        const std::uint32_t edges = CompareEdges();
        if ((edges & kEdgeNone) != 0) {
            settler.path_mode = kPathRestart;
        } else {
            // Bit 0 (kEdgeLeftHand) becomes kPathEdgeLeft.
            const auto side = static_cast<std::uint8_t>(((edges & kEdgeLeftHand) << 4) & 0xff);
            settler.path_mode = static_cast<std::uint8_t>(
                side | (settler.path_mode & (kPathRetries | layout::kPathFollowEdge)) | layout::kPathFollowEdge);
        }
    }
    SetPhase(kPhaseFindPath);
    return kNoStep;
}

// 0x4a33d0: The step in `direction` is taken by another settler: if that settler is idle in the same area, or a queue
// of walking settlers leads back to this one, they swap or give way (0x10); if another settler waits for this one, a
// random free direction is chosen (0x40); otherwise the settler has to wait (8).
std::uint32_t Pathfinder::ResolveBlocker(std::uint32_t direction) {
    const auto first = static_cast<std::int32_t>(direction);
    // An idle settler in the same area swaps places.
    const Tile& next = TileAt(StepX(x, first), StepY(y, first));
    if (next.settler != 0 && CGameData::IsIdleJob(SettlerAt(world, next.settler).job) && next.area == area) {
        return direction | kPathSwap;
    }
    // Follow the settlers that wait for each other: a queue that leads back
    // to this settler.
    std::uint32_t current = number;
    std::int32_t count = 0;
    std::int32_t atX = x, atY = y;
    std::int32_t step = first;
    do {
        atX = StepX(atX, step);
        atY = StepY(atY, step);
        const std::uint16_t blocker = TileAt(atX, atY).settler;
        if (blocker == 0) {
            return direction | kPathWait;
        }
        const Settler& other = SettlerAt(world, blocker);
        if (!CGameData::IsWalkingJob(other.job)) {
            return direction | kPathWait;
        }
        if ((other.path_mode & layout::kPathWaiting) == 0 && blocker != number) {
            return direction | kPathWait;
        }
        current = blocker;
        step = other.path_direction;
        ++count;
    } while (current != number && count < kMaxQueue);
    if (count < 2) {
        return direction | kPathWait;
    }
    if (count == 2) {
        const Tile& neighbour = TileAt(StepX(x, first), StepY(y, first));
        if (neighbour.area == area) {
            Settler& other = SettlerAt(world, neighbour.settler);
            const std::uint8_t mode = other.path_mode;
            if ((mode & layout::kPathFollowEdge) != 0) {
                const std::int32_t turned =
                    (mode & layout::kPathEdgeLeft) != 0 ? NextDirection(first) : PreviousDirection(first);
                other.path_direction = static_cast<std::uint8_t>(turned);
                FinishEdgeStep(other);
            }
            return direction | kPathSwap;
        }
    }
    // A queue: try the six directions from a random one.
    std::int32_t random = static_cast<std::int32_t>(world->RandomBelow6());
    for (int i = 0; i < kDirections; ++i) {
        if (CanStep(x, y, random, true)) {
            return static_cast<std::uint32_t>(random) | kStepRandom;
        }
        random = PreviousDirection(random);
    }
    return direction | kPathWait;
}

// 0x4a2c70: Tries to take one step in the sextant towards the waypoint (the better of its two directions first); a step
// blocked by another settler goes to ResolveBlocker; 0x20 when both directions are blocked for good.
std::uint32_t Pathfinder::TryStep() {
    SetPhase(kPhaseTryStep);
    std::int32_t first, second;
    if (along_a > along_b) {
        second = sextant;
        first = NextDirection(sextant);
    } else {
        first = sextant;
        second = NextDirection(sextant);
    }
    chosen = first;
    const auto uFirst = static_cast<std::uint32_t>(first);
    const auto uSecond = static_cast<std::uint32_t>(second);
    std::uint32_t result;
    // Free of settlers first (needEmpty 1), then only passable (0: a
    // settler is in the way).
    if (CanStep(x, y, first, true)) {
        result = uFirst;
    } else if (along_a == 0) {
        result = CanStep(x, y, first, false) ? (uFirst | kPathWait) : (uFirst | kStepBlocked);
    } else if (CanStep(x, y, second, true)) {
        result = uSecond;
    } else if (CanStep(x, y, first, false)) {
        result = uFirst | kPathWait;
    } else if (CanStep(x, y, second, false)) {
        result = uSecond | kPathWait;
    } else {
        result = uFirst | kStepBlocked;
    }
    if ((result & kPathWait) != 0) {
        result = ResolveBlocker(PathDirection(result));
    }
    SetPhase(kPhaseFindPath);
    return result;
}

// 0x4a2660: Compares what the next tiles cost in the two directions of the sextant (or, when the waypoint lies close to axis B,
// in three) and returns the cheapest; with kStepBlocked when every way is blocked.
std::uint32_t Pathfinder::ChooseStepByCost() {
    SetPhase(kPhaseChooseStepByCost);
    // The tile at i * axis A + j * axis B.
    auto freeCost = [&](std::int32_t i, std::int32_t j) {
        return FreeTileCost(x + axis_a_x * i + axis_b_x * j, y + axis_a_y * i + axis_b_y * j);
    };
    auto cost = [&](std::int32_t i, std::int32_t j) {
        return SectorTileCost(x + axis_a_x * i + axis_b_x * j, y + axis_a_y * i + axis_b_y * j);
    };
    // Keeping the settler's direction (turn 0, 5 or 4 after ChooseSextant) makes a way cheaper.
    auto bonus = [&](std::int32_t keeping) { return turn == keeping ? -turn_cost : 0; };
    std::int32_t direction;
    std::int32_t best;
    if (3 * along_a > along_b) {
        // Two candidates: along the axis the waypoint lies closer to, and along the other one.
        const bool closerToA = 3 * along_a > 2 * along_b;
        auto freeAhead = [&](std::int32_t i, std::int32_t j) { return closerToA ? freeCost(i, j) : freeCost(j, i); };
        auto ahead = [&](std::int32_t i, std::int32_t j) { return closerToA ? cost(i, j) : cost(j, i); };
        const std::int32_t straight = ahead(3, 0) + ahead(2, 0);
        const std::int32_t bent = std::min(ahead(2, 0), ahead(1, 1)) + ahead(2, 1) - 3;
        const std::int32_t closer = freeAhead(1, 0) + std::min(straight, bent) + bonus(closerToA ? 0 : 5);
        const std::int32_t otherBent = ahead(2, 1) + ahead(1, 1) - 3;
        const std::int32_t otherStraight = std::min(ahead(1, 1), ahead(0, 2)) + ahead(1, 2);
        const std::int32_t other = freeAhead(0, 1) + std::min(otherBent, otherStraight) + bonus(closerToA ? 5 : 0);
        const bool takeCloser = closer <= other;
        best = std::min(closer, other);
        direction = takeCloser == closerToA ? NextDirection(sextant) : sextant;
    } else {
        // Three: the direction of the sextant and the two beside it.
        const std::int32_t straight = cost(0, 3) + cost(0, 2) - 3;
        const std::int32_t viaPrevious = std::min(cost(0, 2), cost(-1, 2)) + cost(1, 3);
        const std::int32_t viaNext = std::min(cost(0, 2), cost(1, 1)) + cost(1, 2);
        const std::int32_t middle = freeCost(0, 1) + std::min({viaPrevious, viaNext, straight}) + bonus(5);
        const std::int32_t previous = freeCost(-1, 1) + cost(1, 3) + cost(-1, 2) + bonus(4);
        const std::int32_t next = freeCost(1, 0) + cost(1, 1) + cost(1, 2) + bonus(0);
        best = std::min({middle, previous, next});
        if (middle > previous && previous < next) {
            direction = PreviousDirection(sextant);
        } else if (middle > previous || middle > next) {
            direction = NextDirection(sextant);
        } else {
            direction = sextant;
        }
    }
    SetPhase(kPhaseFindPath);
    return static_cast<std::uint32_t>(direction) | (best >= kHopelessScore ? kStepBlocked : 0);
}

// 0x4a3170: One step along an obstacle's edge (keeping a hand on the wall): the first free direction turning from the
// remembered one; when the counted steps are used up, the settler goes back to walking towards its waypoint.
std::uint32_t Pathfinder::FollowEdge() {
    SetPhase(kPhaseFollowEdge);
    const bool leftHand = (settler.path_mode & layout::kPathEdgeLeft) != 0;
    const std::int32_t direction = FirstFreeDirection(x, y, settler.path_direction, leftHand, true);
    const std::int32_t next = leftHand ? NextDirection(direction) : PreviousDirection(direction);
    std::uint32_t result;
    if (direction == -1) {
        result = kNoStep;
        settler.path_mode = SwitchPathMode(settler.path_mode, layout::kPathWalkLine);
    } else if (CanStep(x, y, direction, true)) {
        result = static_cast<std::uint32_t>(direction);
        settler.path_direction = static_cast<std::uint8_t>(next);
        FinishEdgeStep(settler);
    } else {
        result = ResolveBlocker(PathDirection(static_cast<std::uint32_t>(direction)));
        if ((result & kStepRandom) != 0) {
            settler.path_mode = kPathRestart;
            result = PathDirection(result);
        }
        if ((result & kPathSwap) != 0) {
            settler.path_direction = static_cast<std::uint8_t>(next);
            FinishEdgeStep(settler);
        }
        if ((result & kPathWait) != 0) {
            settler.path_mode |= layout::kPathWaiting;
            settler.path_direction = static_cast<std::uint8_t>(PathDirection(result));
        }
    }
    SetPhase(kPhaseFindPath);
    return result;
}

// 0x4a22f0: One step of walking towards the settler's waypoint: picks the direction (by terrain cost when the waypoint
// is still far), tries it, and switches to walking around an obstacle when the way is blocked.
std::uint32_t Pathfinder::WalkLine() {
    SetPhase(kPhaseWalkLine);
    dx = static_cast<std::int32_t>(settler.waypoint_x) - static_cast<std::int32_t>(settler.x);
    dy = static_cast<std::int32_t>(settler.waypoint_y) - static_cast<std::int32_t>(settler.y);
    abs_dx = std::abs(dx);
    abs_dy = std::abs(dy);
    // Far from the waypoint: choose by terrain cost; near it, or when that
    // finds every way blocked, just try the sextant's two directions.
    std::uint32_t result = ChooseSextant();
    if ((result & kTargetNear) == 0) {
        result = ChooseStepByCost();
    }
    if ((result & kStepBlocked) != 0) {  // kTargetNear or ChooseStepByCost's kStepBlocked
        result = TryStep();
    }
    if ((result & kStepRandom) != 0) {
        result = PathDirection(result);
    } else if ((result & kStepBlocked) != 0) {
        settler.path_mode = SwitchPathMode(settler.path_mode, layout::kPathStepOut);
        result = kNoStep;
    } else if ((result & kPathWait) != 0) {
        settler.path_mode |= layout::kPathWaiting;
        settler.path_direction = static_cast<std::uint8_t>(PathDirection(result));
    }
    SetPhase(kPhaseFindPath);
    return result;
}

// A 16.16 coordinate's tile.
std::int32_t TileOf(std::int32_t fixed) { return fixed >> 16; }

void Pathfinder::AdvanceTrace(std::int32_t& px, std::int32_t& py) {
    px += next_step_b ? step_b_x : step_a_x;
    py += next_step_b ? step_b_y : step_a_y;
    next_step_b = !next_step_b;
}

// 0x4a3e30: Follows the straight line from the trace point (the target) back to the settler. If an obstacle is in the
// way, remembers the last free point before it and the blocked direction, moves the trace point to the first free tile
// behind the obstacle and returns 0x20; else 0.
std::uint32_t Pathfinder::TraceLine() {
    SetPhase(kPhaseTraceLine);
    bool hit = false;
    std::uint32_t result = kTraceClear;
    std::int32_t px = trace_x;
    std::int32_t py = trace_y;
    while (TileOf(px) != x || TileOf(py) != y) {
        const std::int32_t ox = px;
        const std::int32_t oy = py;
        AdvanceTrace(px, py);
        if (TileOf(ox) == TileOf(px) && TileOf(oy) == TileOf(py)) {
            continue;
        }
        if (CanEnter(TileOf(px), TileOf(py), false, target_free)) {
            continue;
        }
        hit_direction = DirectionOfStep(TileOf(px) - TileOf(ox), TileOf(py) - TileOf(oy));
        hit = true;
        hit_x = ox;
        hit_y = oy;
        break;
    }
    SetPhase(kPhaseTraceBehind);
    if (hit) {
        // Move the trace point to the first free tile behind the obstacle
        // (or the settler's own tile).
        result = kTraceHit;
        while (TileOf(px) != x || TileOf(py) != y) {
            AdvanceTrace(px, py);
            if ((TileOf(px) == x && TileOf(py) == y) || CanEnter(TileOf(px), TileOf(py), false, target_free)) {
                trace_x = px;
                trace_y = py;
                break;
            }
        }
    }
    SetPhase(kPhasePlanLine);
    return result;
}

void LogWall(const GameText& format, const Settler& settler, std::int32_t x, std::int32_t y) {
    DebugLog(format, static_cast<std::uint32_t>(settler.art), static_cast<std::uint32_t>(settler.job), x, y);
}

// 0x4a4050: Finds a way around the obstacle TraceLine ran into: two walkers start at the last free point, one keeping
// its right hand on the wall and one its left, until one reaches the trace point behind the obstacle or the settler.
// Then the target becomes the point of that walk from which the settler sees furthest round the obstacle (0x40); 0x20
// when a walker reaches the trace point at once (no detour needed); 0x80 when both walks fail.
std::uint32_t Pathfinder::FollowRightWall() {
    std::uint32_t result = kWallNone;
    // No detours while the settler has retries left, or when the obstacle
    // lies beyond the trace point.
    if ((settler.path_mode & kPathRetries) != 0 ||
        DistanceAlong(TileOf(hit_x) - TileOf(trace_x), TileOf(hit_y) - TileOf(trace_y)) >= 0) {
        result = kWallDetour;
    }
    SetPhase(kPhaseWallFirstRound);
    if (result == kWallNone) {
        // Up to two rounds of both walkers: does one of them reach the trace
        // point in the first round?
        std::int32_t ax = TileOf(hit_x), ay = TileOf(hit_y);
        std::int32_t bx = ax, by = ay;
        std::int32_t adir = hit_direction, bdir = hit_direction;
        std::int32_t count = 0;
        for (;;) {
            if (count >= 2) {
                break;  // result is 0 here
            }
            const std::int32_t d = FirstFreeDirection(ax, ay, adir, true, target_free);
            if (d == -1) {
                count = 2;
            } else {
                ax = StepX(ax, d);
                ay = StepY(ay, d);
                adir = NextDirection(d);
                if (ax == TileOf(trace_x) && ay == TileOf(trace_y)) {
                    result = kWallDirect;
                } else {
                    const std::int32_t e = FirstFreeDirection(bx, by, bdir, false, target_free);
                    bdir = e;
                    if (e == -1) {
                        count = 2;
                    } else {
                        bx = StepX(bx, e);
                        by = StepY(by, e);
                        bdir = PreviousDirection(e);
                        if (bx == TileOf(trace_x) && by == TileOf(trace_y)) {
                            result = kWallDirect;
                        }
                    }
                }
                ++count;
            }
            if (result != kWallNone) {
                if (count == 2) {
                    result = kWallNone;  // found in the second round: ignored
                }
                break;
            }
        }
    }
    SetPhase(kPhaseWallWalk);
    if (result != kWallDirect) {
        // Both walkers go on until one reaches the trace point or the
        // settler; each remembers the point of its walk at the extreme angle
        // seen from the settler.
        result = kWallNone;
        std::int32_t ax = TileOf(hit_x), ay = TileOf(hit_y);
        std::int32_t bx = ax, by = ay;
        std::int32_t adir = hit_direction, bdir = hit_direction;
        std::int32_t lastA = kNoAngle, turnsA = 0, bestA = -255, bestAx = 0, bestAy = 0;
        // The left-wall walker's angle starts one turn lower.
        std::int32_t lastB = kNoAngle, turnsB = -kFullTurn, bestB = 255, bestBx = 0, bestBy = 0;
        angle_base = Angle(world, dx, dy);
        std::int32_t counter = 0;
        do {
            if (result != kWallNone && result != kWallFailed && result != kWallLeftStuck) {
                break;
            }
            ++counter;
            bool doB = true;
            if (result != kWallFailed) {
                // The right-wall walker (unless it is stuck).
                const std::int32_t d = FirstFreeDirection(ax, ay, adir, true, target_free);
                adir = d;
                if (d == -1) {
                    if (result == kWallLeftStuck) {
                        result = kWallBothStuck;
                        if (!target_free) {
                            LogWall(texts::kRightWallNoDirection, settler, ax, ay);
                        }
                        doB = false;
                    } else {
                        result = kWallFailed;
                    }
                } else {
                    ax = StepX(ax, d);
                    ay = StepY(ay, d);
                    adir = NextDirection(d);
                    if (ax == TileOf(hit_x) && ay == TileOf(hit_y)) {  // back at the start
                        if (result == kWallLeftStuck) {
                            result = kWallBothStuck;
                            if (!target_free) {
                                LogWall(texts::kRightWallNoWay, settler, ax, ay);
                            }
                            doB = false;
                        } else {
                            result = kWallFailed;
                        }
                    } else if ((ax == TileOf(trace_x) && ay == TileOf(trace_y)) || (ax == x && ay == y)) {
                        if (target_x == bestAx && target_y == bestAy && result == kWallLeftStuck && !target_free) {
                            LogWall(texts::kRightWallNoAngle, settler, ax, ay);
                        }
                        target_x = bestAx;
                        target_y = bestAy;
                        result = kWallDetour;
                        doB = false;
                    } else {
                        const std::int32_t angle = TrackAngle(x - ax, y - ay, lastA, turnsA);
                        if (angle >= bestA) {
                            bestA = angle;
                            bestAx = ax;
                            bestAy = ay;
                        }
                        if (result == kWallLeftStuck) {
                            doB = false;
                        }
                    }
                }
            }
            if (doB) {
                // The left-wall walker (unless it is stuck).
                const std::int32_t e = FirstFreeDirection(bx, by, bdir, false, target_free);
                bdir = e;
                if (e == -1) {
                    if (result == kWallFailed) {
                        result = kWallBothStuck;
                        if (!target_free) {
                            LogWall(texts::kLeftWallNoDirection, settler, bx, by);
                        }
                    } else {
                        result = kWallLeftStuck;
                    }
                } else {
                    bx = StepX(bx, e);
                    by = StepY(by, e);
                    bdir = PreviousDirection(e);
                    if (bx == TileOf(hit_x) && by == TileOf(hit_y)) {  // back at the start
                        if (result == kWallFailed) {
                            result = kWallBothStuck;
                            if (!target_free) {
                                LogWall(texts::kLeftWallNoWay, settler, bx, by);
                            }
                        } else {
                            result = kWallLeftStuck;
                        }
                    } else if ((bx == TileOf(trace_x) && by == TileOf(trace_y)) || (bx == x && by == y)) {
                        if (target_x == bestBx && target_y == bestBy && result == kWallFailed && !target_free) {
                            LogWall(texts::kLeftWallNoAngle, settler, bx, by);
                        }
                        target_x = bestBx;
                        target_y = bestBy;
                        result = kWallDetour;
                    } else {
                        const std::int32_t angle = TrackAngle(x - bx, y - by, lastB, turnsB);
                        if (angle <= bestB) {
                            bestB = angle;
                            bestBx = bx;
                            bestBy = by;
                        }
                    }
                }
            }
        } while (counter < kWallWalkSteps);
        if (counter == kWallWalkSteps || result == kWallBothStuck) {
            result = kWallFailed;
        }
    }
    SetPhase(kPhasePlanLine);
    return result;
}

// 0x4a3ab0: Plans the next straight leg of a settler's way: a line from the target to the settler; if an obstacle
// blocks it, a point beside the obstacle becomes the intermediate target (several rounds); the end point becomes the
// settler's waypoint and the settler then walks there.
std::uint32_t Pathfinder::PlanLine() {
    const std::uint32_t retries = settler.path_mode & kPathRetries;
    SetPhase(kPhasePlanLine);
    bool done = false;
    target_x = settler.target_x;
    target_y = settler.target_y;
    target_free = CanEnter(target_x, target_y, false, true);
    std::int32_t counter = 0;
    std::uint32_t status = kTraceHit;
    while (status != kWallNone) {
        ++counter;
        // Too many rounds towards a free target tile: aim at the real target
        // as if it were occupied; too many of those: give up.
        if (target_free && counter >= kPlanRoundsFreeTarget) {
            target_free = false;
            target_x = settler.target_x;
            target_y = settler.target_y;
            counter = 0;
        }
        if (!target_free && counter >= kPlanRounds) {
            counter = 0;
            done = true;
        }
        status = kTraceHit;
        dx = static_cast<std::int32_t>(settler.x) - target_x;
        dy = static_cast<std::int32_t>(settler.y) - target_y;
        abs_dx = std::abs(dx);
        abs_dy = std::abs(dy);
        // The trace starts at the centre of the target tile (16.16).
        trace_y = static_cast<std::int32_t>((static_cast<std::uint32_t>(target_y) << 16) + kFixedHalf);
        trace_x = static_cast<std::int32_t>((static_cast<std::uint32_t>(target_x) << 16) + kFixedHalf);
        const std::int32_t direction = DirectionOfDelta(dx, dy);
        sextant = direction;
        // Per direction: the coefficients that split (dx, dy) into the two axis components and the two axes.
        const std::int32_t* split = g_pathSplitTable[direction];
        along_a = split[0] * dx + split[1] * dy;
        along_b = split[2] * dx + split[3] * dy;
        const std::int32_t* axes = g_pathAxisTable[direction];
        axis_a_x = axes[0];
        axis_b_x = axes[1];
        axis_a_y = axes[2];
        axis_b_y = axes[3];
        SetupLineStep();
        if (done) {
            break;
        }
        bool stop = false;
        // kTraceHit from TraceLine and kWallDirect from FollowRightWall (both
        // 0x20) trace again; kWallDetour (0x40) plans from the new target.
        while (status == kTraceHit) {
            status = TraceLine();
            if (status != kTraceClear) {
                status = FollowRightWall();
            }
            if (status == kWallFailed) {
                if (target_free) {
                    target_free = false;
                    target_x = settler.target_x;
                    target_y = settler.target_y;
                } else {
                    done = true;
                    stop = true;
                }
            }
        }
        if (stop) {
            break;
        }
    }
    settler.waypoint_x = static_cast<std::uint16_t>(target_x);
    settler.waypoint_y = static_cast<std::uint16_t>(target_y);
    // One retry is used up.
    settler.path_mode = static_cast<std::uint8_t>((retries >= kPathOneRetry ? retries - kPathOneRetry : retries) |
                                                  layout::kPathWalkLine);
    SetPhase(kPhaseFindPath);
    return done ? kPlanGaveUp : 0;
}

Pathfinder::Pathfinder(CGameData* game, std::uint32_t settlerNumber)
    : world(game),
      number(settlerNumber),
      settler(SettlerAt(game, settlerNumber)),
      x(settler.x),
      y(settler.y),
      walk_region(TileAt(x, y).walk_region),
      area(TileAt(x, y).area),
      wide_region(TileAt(x, y).wide_region),
      sector_type(game->SettlerGroup(settlerNumber)),
      turn(settler.direction < kDirectionCount ? static_cast<std::int32_t>(settler.direction) : kNoDirection),
      turn_cost(g_settlerTypeTurnCost[Value(settler.art)]) {}

std::uint32_t Pathfinder::Run() {
    const Tile& here = TileAt(x, y);
    if (!SameRegion(sector_type, here, TileAt(settler.target_x, settler.target_y))) {
        return kPathNoWay;
    }
    // Unlike SetPhase with the walk region in place of the area.
    g_pathPhase = (((walk_region << 8) | sector_type) << 8) | kPhaseFindPath;
    settler.path_mode &= static_cast<std::uint8_t>(~layout::kPathWaiting);
    std::uint32_t result = kNoStep;
    constexpr int kRounds = 3;
    for (int round = 0; round < kRounds; ++round) {
        // On the waypoint, or the waypoint lies in another region: plan anew.
        if (x == settler.waypoint_x && y == settler.waypoint_y) {
            settler.path_mode = SwitchPathMode(settler.path_mode, layout::kPathPlanLine);
        }
        if ((settler.path_mode & layout::kPathPlanLine) == 0 &&
            !SameRegion(sector_type, here, TileAt(settler.waypoint_x, settler.waypoint_y))) {
            settler.path_mode = SwitchPathMode(settler.path_mode, layout::kPathPlanLine);
        }
        // The modes run in this order; each may switch to a later one.
        if ((settler.path_mode & layout::kPathPlanLine) != 0) {
            result = PlanLine();
            if (result == kPlanGaveUp) {
                g_pathPhase = 0;
                return kPathNoWay;
            }
        }
        if ((settler.path_mode & layout::kPathWalkLine) != 0) {
            result = WalkLine();
        }
        if ((settler.path_mode & layout::kPathStepOut) != 0) {
            result = StartEdgeWalk();
        }
        if ((settler.path_mode & layout::kPathFollowEdge) != 0) {
            result = FollowEdge();
        }
        if (result != kNoStep) {
            g_pathPhase = 0;
            return result;
        }
    }
    // Three rounds without a step: turn to the waypoint (on the waypoint to the target) and wait.
    const bool onWaypoint = x == settler.waypoint_x && y == settler.waypoint_y;
    const std::int32_t toX = onWaypoint ? settler.target_x : settler.waypoint_x;
    const std::int32_t toY = onWaypoint ? settler.target_y : settler.waypoint_y;
    return static_cast<std::uint32_t>(DirectionOfDelta(toX - x, toY - y)) | kPathWait;
}

}  // namespace

// 0x4a1ee0: The direction 0..5 in which a walking settler steps next, with kPathWait when it has to wait; kPathNoWay when its
// target lies in another region or no step is possible this tick.
std::uint32_t FindPath(CGameData* world, std::uint32_t number) { return Pathfinder(world, number).Run(); }

S3RE_METHOD(0x004a36a0, Pathfinder::CanEnter);
S3RE_METHOD(0x004a3870, Pathfinder::SectorTileCost);
S3RE_METHOD(0x004a3940, Pathfinder::FreeTileCost);
S3RE_FUNCTION(0x004a3a40, DirectionOfDelta);
S3RE_FUNCTION(0x004a4b00, DirectionOfStep);
S3RE_METHOD(0x004a4860, Pathfinder::DistanceAlong);
S3RE_FUNCTION(0x004a49d0, Angle);
S3RE_METHOD(0x004a48f0, Pathfinder::TrackAngle);
S3RE_METHOD(0x004a23e0, Pathfinder::ChooseSextant);
S3RE_METHOD(0x004a3d30, Pathfinder::SetupLineStep);
S3RE_METHOD(0x004a2ec0, Pathfinder::StepOut);
S3RE_METHOD(0x004a2f70, Pathfinder::CompareEdges);
S3RE_METHOD(0x004a2e20, Pathfinder::StartEdgeWalk);
S3RE_METHOD(0x004a33d0, Pathfinder::ResolveBlocker);
S3RE_METHOD(0x004a2c70, Pathfinder::TryStep);
S3RE_METHOD(0x004a2660, Pathfinder::ChooseStepByCost);
S3RE_METHOD(0x004a3170, Pathfinder::FollowEdge);
S3RE_METHOD(0x004a22f0, Pathfinder::WalkLine);
S3RE_METHOD(0x004a3e30, Pathfinder::TraceLine);
S3RE_METHOD(0x004a4050, Pathfinder::FollowRightWall);
S3RE_METHOD(0x004a3ab0, Pathfinder::PlanLine);
S3RE_FUNCTION(0x004a1ee0, FindPath);

}  // namespace s3re::game

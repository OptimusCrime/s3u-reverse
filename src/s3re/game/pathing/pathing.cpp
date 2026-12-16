// The pathfinder (E:\Siedler3\Dirk\Pathing.cpp, the "Pathing" source file;
// 0x4a1ee0..0x4a4b20). Pathing::FindPath (0x4a1ee0) is called by
// CGameData::WalkSettler for one settler and returns the direction of its
// next step; it keeps its state in a layout::PathState (pathing.h) that it
// passes to the helpers below. Every helper is thiscall (ECX = world) unless
// noted; "state" is the PathState pointer, the first stack argument.
// Assertions call Win32::ThrowAssertmentFailed (0x6119b0) with the file name
// 0x69f9dc and never return.
//
// Pathing::TileCost (0x004a36a0): (state, x, y, needEmpty, withCost,
//   blockBusy; the last three are bytes) ret 0x18. EAX = 0x10000 (blocked)
//   if the tile is outside the state's region (sector type 1: Tile::area ==
//   state.area, 2: Tile::walk_region == state.walk_region, 3:
//   Tile::wide_region == state.wide_region; compared as 32-bit values), or
//   needEmpty and a settler stands there, or blockBusy and a settler stands
//   there whose job IsStationaryJob (0x4fa880). Else withCost ? the terrain
//   cost (signed byte table 0x65857c by Tile::terrain) : 0. Another sector
//   type: assertion "Unsupported SectorType", line 0x409.
// Pathing::SectorTileCost (0x004a3870): (state, x, y) ret 0xc: the region
//   test of TileCost only; EAX = terrain cost or 0x10000. Assertion line
//   0x426.
// Pathing::FreeTileCost (0x004a3940): (state, x, y) ret 0xc: 0x10000 if a
//   settler stands there or the region differs, else the terrain cost.
//   Assertion line 0x449 (before anything is read).
// Pathing::DirectionOfDelta (0x004a3a40): (dx, dy) ret 8, ECX unused: the
//   direction 0..5 whose sextant holds (dx, dy) (pathing.h numbering): dx > 0,
//   dy >= 0: 0 if dx > dy else 1; dx <= 0, dy > 0: 2; dx < 0, dy <= 0: 3 if
//   dx < dy else 4; dx >= 0, dy < 0: 5. (0, 0): assertion "Das solltest du
//   schon schaffen" (you should be able to manage that), line 0x493.
// Pathing::DirectionOfStep (0x004a4b00): (dx, dy) ret 8, ECX unused: the
//   direction of a unit step (each -1..1): (dy != 0) + (dx == 0 ? 1 + (dy ==
//   -1 ? 3 : 0) : dx == -1 ? 3 : 0). No check of the input.
// Pathing::DistanceAlong (0x004a4860, was "AreaDirection"): (state, a,
//   b) ret 0xc, ECX unused: by state.sextant (jump table 0x4a48d0): 0, 1:
//   max(a, b); 2: b - a; 3, 4: max(-a, -b); 5: a - b. Other values:
//   assertion "Invalid area", line 0x716 (EAX would be a).
// Pathing::Angle (0x004a49d0): (dx, dy) ret 8: a pseudo angle of (dx, dy)
//   in 0..0x80000 (0x20000 per quadrant) from the reciprocal table at world
//   +0x1539528 (0x10000 / i): quadrant base plus or minus min/max *
//   reciprocal[max]; see the code. 32-bit wrapping products. (0, 0):
//   assertion "Invalid angle selection", line 0x76c.
// Pathing::TrackAngle (0x004a48f0): (state, dx, dy, int* last, int* turns)
//   ret 0x14, ECX = world (passed on to Angle): a = Angle(dx, dy) -
//   state.angle_base, + 0x80000 if negative; if *last != 0x7fffffff and the
//   angle crossed the 0 line (last < 0x30000 and a > 0x50000: *turns -=
//   0x80000; last > 0x50000 and a < 0x30000: *turns += 0x80000); *last = a;
//   EAX = *turns + a: the angle accumulated over whole turns. The original
//   wraps it in try/catch(...) whose handler logs "PATH: %i %i %i %i %i"
//   (DebugLog, silent in the release build) and rethrows; ours has no
//   handler, so only that log line is missing when Angle asserts.
// Pathing::ChooseSextant (0x004a23e0): (state) ret 4: from state.dx/dy:
//   the sextant (DirectionOfDelta's numbering), its axes A = that direction
//   and B = the next one (axis_a/b_x/y), the components along_a/along_b
//   ((dx, dy) = along_a * A + along_b * B), state.turn advanced by 5, 4, 3, 2,
//   1, 0 for sextants 0..5 (each +1 wraps to 0 only at exactly 6), state
//   .sextant = the sextant. EAX = the sextant | 0x20 when the target is
//   near: sextants 0, 1: dx < 3 and dy < 3; 2: dy - dx < 3; 3, 4: abs_dx < 3
//   or abs_dy < 3 (the caller's fields); 5: dx - dy < 3. (0, 0): assertion
//   line 0x140 (same text as DirectionOfDelta). Phases 3 -> 1.
// Pathing::SetupLineStep (0x004a3d30): (state) ret 4, stdcall (ECX not
//   used): with a = along_a, b = along_b: if a > b: f = (b << 16) / a and
//   step_a = 0x10000 * axis A, step_b = f * axis B; else f = (a << 16) / b,
//   step_a = 0x10000 * axis B, step_b = f * axis A (x and y each, 32-bit
//   products; signed division, b = 0 there divides by zero like the
//   original); unk94 = 0. Phases 0x64 -> 0xa; EAX = the final marker.
//
// Phase marker (g_pathPhase, see pathing.h): written on entry and exit
// of the helpers that do so in the original, with the same three stores.

#include "game/pathing/pathing.h"

#include "game/debug_log.h"
#include "game/enums/terrain.h"
#include "game/enums/directions.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/world.h"
#include "hooks.h"
#include "test/difftest.h"
#include "test/world_buffer.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace s3re::game {

using layout::PathState;

namespace {

using layout::Settler;
using layout::Tile;

// The tile costs' "impassable" (TileCost and friends): above every
// terrain cost.
constexpr std::int32_t kBlocked = 0x10000;

// What the helpers return to their callers inside the pathfinder (the
// directions 0..5 in the low bits, as FindPath's own result, pathing.h).
constexpr std::uint32_t kNoStep = kPathNoWay;   // 0xff: no direction this round
constexpr std::uint32_t kStepBlocked = 0x20;    // every way is blocked for good
constexpr std::uint32_t kStepRandom = 0x40;     // ResolveBlocker: a random free direction instead
// ChooseSextant: the target is within kNearSteps; the sextant is in the low
// five bits.
constexpr std::uint32_t kTargetNear = 0x20;
constexpr std::uint32_t kSextantBits = 0x1f;
constexpr std::int32_t kNearSteps = 3;
// TryStep compares the costs with 0xffff, not kBlocked (the same for the
// costs TileCost returns).
constexpr std::int32_t kTryStepLimit = 0xffff;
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

// The progress phases (g_pathPhase, pathing.h) of the helpers.
constexpr std::uint32_t kPhaseFindPath = 1;
constexpr std::uint32_t kPhaseWalkLine = 2;
constexpr std::uint32_t kPhaseChooseSextant = 3;
constexpr std::uint32_t kPhaseChooseStepByCost = 4;
constexpr std::uint32_t kPhaseTryStep = 5;
constexpr std::uint32_t kPhaseStartEdgeWalk = 6;
constexpr std::uint32_t kPhaseFollowEdge = 8;
constexpr std::uint32_t kPhasePlanLine = 10;           // also when SetupLineStep, TraceLine and FollowRightWall end
constexpr std::uint32_t kPhaseSetupLineStep = 100;     // 0x64
constexpr std::uint32_t kPhaseTraceLine = 101;         // 0x65
constexpr std::uint32_t kPhaseTraceBehind = 102;       // 0x66: past the obstacle
constexpr std::uint32_t kPhaseWallFirstRound = 103;    // 0x67
constexpr std::uint32_t kPhaseWallWalk = 104;          // 0x68

// The assertions' line numbers in Pathing.cpp.
constexpr std::uint32_t kLineTileCost = 1033;         // 0x409
constexpr std::uint32_t kLineSectorTileCost = 1062;   // 0x426
constexpr std::uint32_t kLineFreeTileCost = 1097;     // 0x449
constexpr std::uint32_t kLineDirectionOfDelta = 1171; // 0x493
constexpr std::uint32_t kLineDistanceAlong = 1814;    // 0x716
constexpr std::uint32_t kLineAngle = 1900;            // 0x76c
constexpr std::uint32_t kLineChooseSextant = 320;     // 0x140

// Pathing::Angle's units: 0x20000 per quarter turn.
constexpr std::int32_t kQuarterTurn = 0x20000;
constexpr std::int32_t kFullTurn = 4 * kQuarterTurn;
constexpr std::int32_t kNoAngle = 0x7fffffff;  // TrackAngle: no angle seen yet

// 16.16 fixed point (SetupLineStep, TraceLine).
constexpr std::int32_t kFixedOne = 0x10000;
constexpr std::uint32_t kFixedHalf = 0x8000;

// Sets the progress marker (three stores, as the original); returns the
// final value (some helpers leave it in EAX).
std::uint32_t SetPathPhase(const PathState& state, std::uint32_t phase) {
    volatile std::uint32_t& marker = g_pathPhase;
    marker = phase;
    const std::uint32_t withType = (state.sector_type << 8) | phase;
    marker = withType;
    const std::uint32_t value = withType | (state.area << 16);
    marker = value;
    return value;
}

Tile& TileAt(CGameData* world, std::int32_t x, std::int32_t y) {
    return TileAtOffset(world, TileOffset(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y)));
}

// The settler record `number` (a 16-bit tile field, so it may lie past the
// 32000 records like in the original).
Settler& SettlerAt(CGameData* world, std::uint32_t number) {
    return *(world->settlers + number);
}

bool IsValidSectorType(const PathState& state) {
    return state.sector_type == 1 || state.sector_type == 2 || state.sector_type == 3;
}

// The region test; the sector type must be valid.
bool InSector(const PathState& state, const Tile& tile) {
    switch (state.sector_type) {
        case 2:
            return tile.walk_region == state.walk_region;
        case 1:
            return tile.area == state.area;
        default:
            return tile.wide_region == state.wide_region;
    }
}

std::int32_t TerrainCost(const Tile& tile) {
    return g_terrainCost[tile.terrain];
}

std::int32_t Negate(std::int32_t value) {
    return static_cast<std::int32_t>(0u - static_cast<std::uint32_t>(value));
}

std::int32_t Abs(std::int32_t value) {
    return value < 0 ? Negate(value) : value;
}

// world->reciprocal[index] with the original's 32-bit address arithmetic
// (the index comes from |dx|, |dy| and is not checked).
std::int32_t Reciprocal(CGameData* world, std::int32_t index) {
    const std::uint32_t address = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world)) +
                                  static_cast<std::uint32_t>(offsetof(CGameData, reciprocal)) +
                                  static_cast<std::uint32_t>(index) * 4u;
    return *reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(address));
}

std::int32_t Mul(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) * static_cast<std::uint32_t>(b));
}

// n quarter turns (Angle's units) as an unsigned value, for 32-bit
// wrapping sums.
constexpr std::uint32_t QuarterTurns(std::uint32_t n) {
    return n * static_cast<std::uint32_t>(kQuarterTurn);
}

}  // namespace

using TileCostFn = std::int32_t(__fastcall*)(CGameData* world, void* edx, PathState* state, std::int32_t x,
                                             std::int32_t y, std::uint32_t needEmpty, std::uint32_t withCost,
                                             std::uint32_t blockBusy);
using StateTileFn = std::int32_t(__fastcall*)(CGameData* world, void* edx, PathState* state, std::int32_t x,
                                              std::int32_t y);
using DeltaFn = std::int32_t(__fastcall*)(CGameData* world, void* edx, std::int32_t dx, std::int32_t dy);
using StateFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, PathState* state);
using SettlerStateFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, Settler* settler, PathState* state);
using ResolveFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, PathState* state, std::uint32_t direction);
using FindPathFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t settler);
using TrackAngleFn = std::int32_t(__fastcall*)(CGameData* world, void* edx, PathState* state, std::int32_t dx,
                                               std::int32_t dy, std::int32_t* last, std::int32_t* turns);

// Purpose: The pathfinder's test of one tile: whether a settler may step there (same region, maybe
// free of others) and, if wanted, how expensive the tile's terrain is to walk on.
std::int32_t __fastcall Pathing_TileCost(CGameData* world, void*, PathState* state, std::int32_t x, std::int32_t y,
                                         std::uint32_t needEmpty, std::uint32_t withCost, std::uint32_t blockBusy) {
    if (!IsValidSectorType(*state)) {
        Win32_ThrowAssertmentFailed(texts::kUnsupportedSectorType, texts::kPathingFile, kLineTileCost);
        return kBlocked;
    }
    const Tile& tile = TileAt(world, x, y);
    if (!InSector(*state, tile)) {
        return kBlocked;
    }
    if (static_cast<std::uint8_t>(needEmpty) != 0 && tile.settler != 0) {
        return kBlocked;
    }
    if (static_cast<std::uint8_t>(blockBusy) != 0 && tile.settler != 0 &&
        static_cast<std::uint8_t>(
            CGameData_IsStationaryJob(world, nullptr, Value(SettlerAt(world, tile.settler).job))) != 0) {
        return kBlocked;
    }
    if (static_cast<std::uint8_t>(withCost) == 0) {
        return 0;
    }
    return TerrainCost(tile);
}

// Purpose: The terrain cost of a tile for the pathfinder, or "blocked" when the tile lies outside the
// region the settler must stay in.
std::int32_t __fastcall Pathing_SectorTileCost(CGameData* world, void*, PathState* state, std::int32_t x,
                                               std::int32_t y) {
    if (!IsValidSectorType(*state)) {
        Win32_ThrowAssertmentFailed(texts::kUnsupportedSectorType, texts::kPathingFile, kLineSectorTileCost);
        return kBlocked;
    }
    const Tile& tile = TileAt(world, x, y);
    return InSector(*state, tile) ? TerrainCost(tile) : kBlocked;
}

// Purpose: Like SectorTileCost, but a tile with a settler on it also counts as blocked.
std::int32_t __fastcall Pathing_FreeTileCost(CGameData* world, void*, PathState* state, std::int32_t x,
                                             std::int32_t y) {
    if (!IsValidSectorType(*state)) {
        Win32_ThrowAssertmentFailed(texts::kUnsupportedSectorType, texts::kPathingFile, kLineFreeTileCost);
        return kBlocked;
    }
    const Tile& tile = TileAt(world, x, y);
    if (tile.settler != 0 || !InSector(*state, tile)) {
        return kBlocked;
    }
    return TerrainCost(tile);
}

// Purpose: The hexagonal direction (0..5) in which an offset (dx, dy) lies.
std::int32_t __fastcall Pathing_DirectionOfDelta(CGameData*, void*, std::int32_t dx, std::int32_t dy) {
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

// Purpose: The direction number of a single step to a neighbouring tile.
std::int32_t __fastcall Pathing_DirectionOfStep(CGameData*, void*, std::int32_t dx, std::int32_t dy) {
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

// Purpose: How far an offset reaches in the direction the pathfinder is currently heading (a hexagonal
// distance measure along the current sextant).
std::int32_t __fastcall Pathing_DistanceAlong(CGameData*, void*, PathState* state, std::int32_t a, std::int32_t b) {
    switch (static_cast<std::uint32_t>(state->sextant)) {
        case 0:
        case 1:
            return a > b ? a : b;
        case 2:
            return static_cast<std::int32_t>(static_cast<std::uint32_t>(b) - static_cast<std::uint32_t>(a));
        case 3:
        case 4: {
            const std::int32_t na = Negate(a);
            const std::int32_t nb = Negate(b);
            return na > nb ? na : nb;
        }
        case 5:
            return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b));
        default:
            Win32_ThrowAssertmentFailed(texts::kInvalidArea, texts::kPathingFile, kLineDistanceAlong);
            return a;
    }
}

// Purpose: A cheap angle of the offset (dx, dy) (0..0x80000 for a full turn), used when the pathfinder
// follows a wall around an obstacle.
// Per quadrant (kQuarterTurn each): its base plus or minus min/max as a
// fraction of a quarter turn (reciprocal table: 0x10000 / i).
std::int32_t __fastcall Pathing_Angle(CGameData* world, void*, std::int32_t dx, std::int32_t dy) {
    const std::int32_t ax = Abs(dx);
    const std::int32_t ay = Abs(dy);
    if (dx >= 0) {
        if (dy < 0) {
            if (ay > ax) {
                return Mul(Reciprocal(world, ay), ax);
            }
            return static_cast<std::int32_t>(QuarterTurns(1) - static_cast<std::uint32_t>(Mul(Reciprocal(world, ax), ay)));
        }
        if (dx > 0) {
            if (ax > ay) {
                return static_cast<std::int32_t>(static_cast<std::uint32_t>(Mul(Reciprocal(world, ax), ay)) + QuarterTurns(1));
            }
            return static_cast<std::int32_t>(QuarterTurns(2) - static_cast<std::uint32_t>(Mul(Reciprocal(world, ay), ax)));
        }
    }
    if (dy > 0) {
        if (ay > ax) {
            return static_cast<std::int32_t>(static_cast<std::uint32_t>(Mul(Reciprocal(world, ay), ax)) + QuarterTurns(2));
        }
        return static_cast<std::int32_t>(QuarterTurns(3) - static_cast<std::uint32_t>(Mul(Reciprocal(world, ax), ay)));
    }
    if (dx < 0 && dy <= 0) {
        if (ax > ay) {
            return static_cast<std::int32_t>(static_cast<std::uint32_t>(Mul(Reciprocal(world, ax), ay)) + QuarterTurns(3));
        }
        return static_cast<std::int32_t>(QuarterTurns(4) - static_cast<std::uint32_t>(Mul(Reciprocal(world, ay), ax)));
    }
    Win32_ThrowAssertmentFailed(texts::kInvalidAngle, texts::kPathingFile, kLineAngle);
    return 0;
}

// Purpose: Follows the angle to a point while walking around an obstacle, counting whole turns, so
// that the pathfinder notices when it has circled the obstacle.
std::int32_t __fastcall Pathing_TrackAngle(CGameData* world, void*, PathState* state, std::int32_t dx,
                                           std::int32_t dy, std::int32_t* last, std::int32_t* turns) {
    std::int32_t angle = static_cast<std::int32_t>(static_cast<std::uint32_t>(Pathing_Angle(world, nullptr, dx, dy)) -
                                                   static_cast<std::uint32_t>(state->angle_base));
    if (angle < 0) {
        angle = static_cast<std::int32_t>(static_cast<std::uint32_t>(angle) + QuarterTurns(4));
    }
    // Crossing the zero line between 1.5 and 2.5 quarter turns either side
    // counts a whole turn.
    constexpr std::int32_t kLow = 3 * kQuarterTurn / 2;   // 0x30000
    constexpr std::int32_t kHigh = 5 * kQuarterTurn / 2;  // 0x50000
    const std::int32_t previous = *last;
    if (previous != kNoAngle) {
        if (previous < kLow && angle > kHigh) {
            *turns = static_cast<std::int32_t>(static_cast<std::uint32_t>(*turns) - QuarterTurns(4));
        } else if (previous > kHigh && angle < kLow) {
            *turns = static_cast<std::int32_t>(static_cast<std::uint32_t>(*turns) + QuarterTurns(4));
        }
    }
    *last = angle;
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(*turns) + static_cast<std::uint32_t>(angle));
}

namespace {

// state.turn + steps, each +1 wrapping to 0 only at exactly 6 (a turn of
// 1000, "no direction", stays far off).
void AdvanceTurn(PathState& state, int steps) {
    std::int32_t turn = state.turn;
    for (int i = 0; i < steps; ++i) {
        ++turn;
        if (turn == static_cast<std::int32_t>(kDirectionCount)) {
            turn = 0;
        }
    }
    state.turn = turn;
}

void SetAxes(PathState& state, std::int32_t ax, std::int32_t bx, std::int32_t ay, std::int32_t by) {
    state.axis_a_x = ax;
    state.axis_b_x = bx;
    state.axis_a_y = ay;
    state.axis_b_y = by;
}

}  // namespace

// Purpose: Splits the way to the target into the two neighbour directions that span it (the sextant),
// and says whether the target is already close.
std::uint32_t __fastcall Pathing_ChooseSextant(CGameData*, void*, PathState* state) {
    PathState& s = *state;
    SetPathPhase(s, kPhaseChooseSextant);
    const std::int32_t dx = s.dx;
    const std::int32_t dy = s.dy;
    std::uint32_t result;
    auto diff = [](std::int32_t a, std::int32_t b) {
        return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b));
    };
    if (dx > 0 && dy >= 0) {
        if (dx > dy) {
            result = 0;
            s.along_a = dy;
            s.along_b = diff(dx, dy);
            SetAxes(s, 1, 1, 1, 0);
            AdvanceTurn(s, 5);
        } else {
            result = 1;
            s.along_b = dx;
            s.along_a = diff(dy, dx);
            SetAxes(s, 0, 1, 1, 1);
            AdvanceTurn(s, 4);
        }
        if (dx < kNearSteps && dy < kNearSteps) {
            result |= kTargetNear;
        }
    } else if (dx <= 0 && dy > 0) {
        result = 2;
        s.along_a = Negate(dx);
        s.along_b = dy;
        SetAxes(s, -1, 0, 0, 1);
        AdvanceTurn(s, 3);
        if (diff(dy, dx) < kNearSteps) {
            result |= kTargetNear;
        }
    } else if (dx < 0 && dy <= 0) {
        if (dx < dy) {
            result = 3;
            s.along_b = diff(dy, dx);
            SetAxes(s, -1, -1, -1, 0);
            s.along_a = Negate(dy);
            AdvanceTurn(s, 2);
        } else {
            result = 4;
            SetAxes(s, 0, -1, -1, -1);
            s.along_b = Negate(dx);
            s.along_a = diff(dx, dy);
            AdvanceTurn(s, 1);
        }
        if (s.abs_dx < kNearSteps || s.abs_dy < kNearSteps) {
            result |= kTargetNear;
        }
    } else if (dx >= 0 && dy < 0) {
        result = 5;
        s.along_a = dx;
        s.along_b = Negate(dy);
        SetAxes(s, 1, 0, 0, -1);
        if (diff(dx, dy) < kNearSteps) {
            result |= kTargetNear;
        }
    } else {
        Win32_ThrowAssertmentFailed(texts::kShouldManage, texts::kPathingFile, kLineChooseSextant);
        result = 0xff;  // not reached
    }
    s.sextant = static_cast<std::int32_t>(result & kSextantBits);
    SetPathPhase(s, kPhaseFindPath);
    return result;
}

// Purpose: Prepares the fixed-point steps for walking a straight line towards the target inside the
// current sextant.
void __fastcall Pathing_SetupLineStep(CGameData*, void*, PathState* state) {
    PathState& s = *state;
    SetPathPhase(s, kPhaseSetupLineStep);
    const std::int32_t a = s.along_a;
    const std::int32_t b = s.along_b;
    std::int32_t majorA, majorB, minorA, minorB;  // weights of axes A and B
    if (a > b) {
        const std::int32_t f = static_cast<std::int32_t>(static_cast<std::uint32_t>(b) << 16) / a;
        majorA = kFixedOne;
        majorB = 0;
        minorA = 0;
        minorB = f;
    } else {
        const std::int32_t f = static_cast<std::int32_t>(static_cast<std::uint32_t>(a) << 16) / b;
        majorA = 0;
        majorB = kFixedOne;
        minorA = f;
        minorB = 0;
    }
    auto sum = [](std::int32_t p, std::int32_t q) {
        return static_cast<std::int32_t>(static_cast<std::uint32_t>(p) + static_cast<std::uint32_t>(q));
    };
    s.step_a_x = sum(Mul(s.axis_a_x, majorA), Mul(s.axis_b_x, majorB));
    s.step_toggle = 0;
    s.step_a_y = sum(Mul(s.axis_a_y, majorA), Mul(s.axis_b_y, majorB));
    s.step_b_x = sum(Mul(s.axis_a_x, minorA), Mul(s.axis_b_x, minorB));
    s.step_b_y = sum(Mul(s.axis_a_y, minorA), Mul(s.axis_b_y, minorB));
    SetPathPhase(s, kPhasePlanLine);
}

namespace {

std::int32_t Add(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}

std::int32_t Min(std::int32_t a, std::int32_t b) {
    return a < b ? a : b;
}

constexpr auto kDirections = static_cast<std::int32_t>(kDirectionCount);

// direction + 1, wrapping only at exactly 6 (like the original).
std::int32_t NextDirection(std::int32_t direction) {
    ++direction;
    return direction == kDirections ? 0 : direction;
}

// direction - 1, 0 becomes 5.
std::int32_t PreviousDirection(std::int32_t direction) {
    return direction == 0 ? kDirections - 1 : direction - 1;
}

// The neighbour of (x, y) in `direction` (any value; the tables are read
// like the original reads them).
std::int32_t StepX(std::int32_t x, std::int32_t direction) {
    return Add(x, g_directionDx[direction]);
}
std::int32_t StepY(std::int32_t y, std::int32_t direction) {
    return Add(y, g_directionDy[direction]);
}

// TileCost(state, neighbour in `direction` of (x, y), ...).
std::int32_t NeighbourCost(CGameData* world, PathState* state, std::int32_t x, std::int32_t y, std::int32_t direction,
                           std::uint32_t needEmpty, std::uint32_t blockBusy) {
    return Pathing_TileCost(world, nullptr, state, StepX(x, direction), StepY(y, direction), needEmpty, 0, blockBusy);
}

// One counted step along the edge is done; after the last one the settler
// walks towards its waypoint again.
void FinishEdgeStep(Settler& settler) {
    if (--settler.path_steps == 0) {
        settler.path_mode = SwitchPathMode(settler.path_mode, layout::kPathWalkLine);
    }
}

}  // namespace

// Purpose: Checks whether the settler can get past an obstacle: steps out up to two tiles in the
// current sextant's direction and reports whether one of them is passable (0), all are blocked
// (0x20) or the walk left the map (0xff; then a passable tile still gives 0).
std::uint32_t __fastcall Pathing_StepOut(CGameData* world, void*, PathState* state) {
    PathState& s = *state;
    const std::int32_t direction = s.sextant;
    std::uint32_t result = kStepOutBlocked;
    s.probe_x = s.x;
    s.probe_y = s.y;
    std::int32_t count = 0;
    do {
        s.probe_x = StepX(s.probe_x, direction);
        s.probe_y = StepY(s.probe_y, direction);
        const auto mapSize = static_cast<std::int32_t>(world->map_size);
        if (s.probe_x < 0 || s.probe_x >= mapSize || s.probe_y < 0 || s.probe_y >= mapSize) {
            result = kStepOutOffMap;
        }
        if (Pathing_TileCost(world, nullptr, state, s.probe_x, s.probe_y, 0, 0, 1) < kBlocked) {
            result = kStepOutFree;
        }
        ++count;
    } while (count < 2 && result == kStepOutBlocked);
    return result;
}

// Purpose: Walks around the obstacle in front of the settler along both of its edges at once (left
// and right hand), at most four steps each, to see which side reaches the free tile found by StepOut
// first; remembers the side and the number of steps in the settler.
std::uint32_t __fastcall Pathing_CompareEdges(CGameData* world, void*, Settler* settler, PathState* state) {
    PathState& s = *state;
    std::int32_t count = 0;
    std::uint32_t result = kEdgeUndecided;
    std::int32_t leftX = s.x, leftY = s.y;
    std::int32_t rightX = s.x, rightY = s.y;
    std::int32_t left = PreviousDirection(s.chosen);
    std::int32_t right = NextDirection(s.chosen);
    while (count < kEdgeSteps) {
        // Left hand: the first free direction, turning clockwise.
        int tries = 0;
        std::int32_t direction = left;
        while (NeighbourCost(world, state, leftX, leftY, direction, 0, 1) >= kBlocked) {
            direction = PreviousDirection(direction);
            if (++tries >= kDirections) {
                direction = -1;
                break;
            }
        }
        left = direction;
        if (direction == -1) {
            count = kEdgeSteps;
        } else {
            leftX = StepX(leftX, direction);
            leftY = StepY(leftY, direction);
            left = NextDirection(direction);
            if (leftX == s.probe_x && leftY == s.probe_y) {
                result = kEdgeLeftHand;
            } else {
                // Right hand, turning the other way.
                tries = 0;
                direction = right;
                while (NeighbourCost(world, state, rightX, rightY, direction, 0, 1) >= kBlocked) {
                    direction = NextDirection(direction);
                    if (++tries >= kDirections) {
                        direction = -1;
                        break;
                    }
                }
                right = direction;
                if (direction == -1) {
                    // + 1 below: the original ends with 5 here (no "all blocked" result)
                    count = kEdgeSteps;
                } else {
                    rightX = StepX(rightX, direction);
                    rightY = StepY(rightY, direction);
                    right = PreviousDirection(direction);
                    if (rightX == s.probe_x && rightY == s.probe_y) {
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
    settler->path_direction = static_cast<std::uint8_t>(s.chosen);
    settler->path_steps = static_cast<std::uint8_t>(count - 1 < 0 ? 0 : count - 1);
    return result;
}

// Purpose: The settler is blocked: checks whether it can get past the obstacle and, if so, starts
// walking along the obstacle's edge on the shorter side; otherwise gives up and plans a new line.
std::uint32_t __fastcall Pathing_StartEdgeWalk(CGameData* world, void*, Settler* settler, PathState* state) {
    SetPathPhase(*state, kPhaseStartEdgeWalk);
    if (Pathing_StepOut(world, nullptr, state) != kStepOutFree) {
        settler->path_mode = kPathRestart;
    } else {
        const std::uint32_t edges = Pathing_CompareEdges(world, nullptr, settler, state);
        if ((edges & kEdgeNone) != 0) {
            settler->path_mode = kPathRestart;
        } else {
            // Bit 0 (kEdgeLeftHand) becomes kPathEdgeLeft.
            const auto side = static_cast<std::uint8_t>(((edges & kEdgeLeftHand) << 4) & 0xff);
            settler->path_mode = static_cast<std::uint8_t>(
                side | (settler->path_mode & (kPathRetries | layout::kPathFollowEdge)) | layout::kPathFollowEdge);
        }
    }
    SetPathPhase(*state, kPhaseFindPath);
    return kNoStep;
}

// Purpose: The step in `direction` is taken by another settler: if that settler is idle in the same
// area, or a queue of walking settlers leads back to this one, they swap or give way (0x10); if
// another settler waits for this one, a random free direction is chosen (0x40); otherwise the settler
// has to wait (8).
std::uint32_t __fastcall Pathing_ResolveBlocker(CGameData* world, void*, PathState* state, std::uint32_t direction) {
    PathState& s = *state;
    const auto first = static_cast<std::int32_t>(direction);
    const std::uint16_t ownArea = TileAt(world, s.x, s.y).area;
    // An idle settler in the same area swaps places.
    const Tile& next = TileAt(world, StepX(s.x, first), StepY(s.y, first));
    if (next.settler != 0 &&
        static_cast<std::uint8_t>(
            CGameData_IsSettlerJob01Or37(world, nullptr, Value(SettlerAt(world, next.settler).job))) != 0 &&
        next.area == ownArea) {
        return direction | kPathSwap;
    }
    // Follow the settlers that wait for each other: a queue that leads back
    // to this settler.
    std::int32_t current = s.settler;
    std::int32_t count = 0;
    std::int32_t x = s.x, y = s.y;
    std::int32_t step = first;
    do {
        x = StepX(x, step);
        y = StepY(y, step);
        const std::uint16_t number = TileAt(world, x, y).settler;
        if (number == 0) {
            return direction | kPathWait;
        }
        const Settler& other = SettlerAt(world, number);
        if (static_cast<std::uint8_t>(CGameData_IsWalkingJob(world, nullptr, Value(other.job))) == 0) {
            return direction | kPathWait;
        }
        if ((other.path_mode & layout::kPathWaiting) == 0 && number != static_cast<std::uint32_t>(s.settler)) {
            return direction | kPathWait;
        }
        current = number;
        step = other.path_direction;
        ++count;
    } while (current != s.settler && count < kMaxQueue);
    if (count < 2) {
        return direction | kPathWait;
    }
    if (count == 2) {
        const Tile& neighbour = TileAt(world, StepX(s.x, first), StepY(s.y, first));
        if (neighbour.area == ownArea) {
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
    std::int32_t random = static_cast<std::int32_t>(CGameData_RandomBelow6(world, nullptr));
    for (int i = 0; i < kDirections; ++i) {
        if (NeighbourCost(world, state, s.x, s.y, random, 1, 1) < kBlocked) {
            return static_cast<std::uint32_t>(random) | kStepRandom;
        }
        random = PreviousDirection(random);
    }
    return direction | kPathWait;
}

// Purpose: Tries to take one step in the sextant towards the waypoint (the better of its two
// directions first); a step blocked by another settler goes to ResolveBlocker; 0x20 when both
// directions are blocked for good.
std::uint32_t __fastcall Pathing_TryStep(CGameData* world, void*, PathState* state) {
    PathState& s = *state;
    SetPathPhase(s, kPhaseTryStep);
    std::int32_t first, second;
    if (s.along_a > s.along_b) {
        second = s.sextant;
        first = NextDirection(s.sextant);
    } else {
        first = s.sextant;
        second = NextDirection(s.sextant);
    }
    s.chosen = first;
    const auto uFirst = static_cast<std::uint32_t>(first);
    const auto uSecond = static_cast<std::uint32_t>(second);
    std::uint32_t result;
    // Free of settlers first (needEmpty 1), then only passable (0: a
    // settler is in the way).
    if (NeighbourCost(world, state, s.x, s.y, first, 1, 1) < kTryStepLimit) {
        result = uFirst;
    } else if (s.along_a == 0) {
        result = NeighbourCost(world, state, s.x, s.y, first, 0, 1) < kTryStepLimit ? (uFirst | kPathWait)
                                                                                     : (uFirst | kStepBlocked);
    } else if (NeighbourCost(world, state, s.x, s.y, second, 1, 1) < kTryStepLimit) {
        result = uSecond;
    } else if (NeighbourCost(world, state, s.x, s.y, first, 0, 1) < kTryStepLimit) {
        result = uFirst | kPathWait;
    } else if (NeighbourCost(world, state, s.x, s.y, second, 0, 1) < kTryStepLimit) {
        result = uSecond | kPathWait;
    } else {
        result = uFirst | kStepBlocked;
    }
    if ((result & kPathWait) != 0) {
        result = Pathing_ResolveBlocker(world, nullptr, state, PathDirection(result));
    }
    SetPathPhase(s, kPhaseFindPath);
    return result;
}

namespace {

// Tile (x, y) + i * axis A + j * axis B of the state.
std::int32_t AxisX(const PathState& s, std::int32_t i, std::int32_t j) {
    return Add(Add(s.x, Mul(s.axis_a_x, i)), Mul(s.axis_b_x, j));
}
std::int32_t AxisY(const PathState& s, std::int32_t i, std::int32_t j) {
    return Add(Add(s.y, Mul(s.axis_a_y, i)), Mul(s.axis_b_y, j));
}

}  // namespace

// Purpose: Compares the terrain costs of the next few tiles on the two (or, near the sextant's edge,
// three) candidate directions and returns the cheapest; 0x20 when every way is blocked.
std::uint32_t __fastcall Pathing_ChooseStepByCost(CGameData* world, void*, PathState* state) {
    PathState& s = *state;
    SetPathPhase(s, kPhaseChooseStepByCost);
    auto freeCost = [&](std::int32_t i, std::int32_t j) {
        return Pathing_FreeTileCost(world, nullptr, state, AxisX(s, i, j), AxisY(s, i, j));
    };
    auto cost = [&](std::int32_t i, std::int32_t j) {
        return Pathing_SectorTileCost(world, nullptr, state, AxisX(s, i, j), AxisY(s, i, j));
    };
    // Keeping the settler's current direction (state.turn 0, 5 or 4 after
    // ChooseSextant) lowers a score by the type's art_cost.
    std::int32_t biasA = 0, biasB = 0, biasC = 0;
    std::uint32_t result;
    std::int32_t best;
    const std::int32_t a3 = Mul(s.along_a, 3);
    if (a3 > Mul(s.along_b, 2) || a3 > s.along_b) {
        // Two candidates. `mirrored`: the target lies closer to axis B, so
        // the roles of the axes swap.
        const bool mirrored = !(a3 > Mul(s.along_b, 2));
        std::int32_t f1, f2, c3, c4, c5, c6, c7, c8;
        if (!mirrored) {
            if (s.turn == 0) biasA = Negate(s.art_cost);
            if (s.turn == 5) biasB = Negate(s.art_cost);
            f1 = freeCost(1, 0);
            f2 = freeCost(0, 1);
            c3 = cost(1, 1);
            c4 = cost(2, 0);
            c5 = cost(0, 2);
            c6 = cost(2, 1);
            c7 = cost(3, 0);
            c8 = cost(1, 2);
        } else {
            if (s.turn == 0) biasB = Negate(s.art_cost);
            if (s.turn == 5) biasA = Negate(s.art_cost);
            f1 = freeCost(0, 1);
            f2 = freeCost(1, 0);
            c3 = cost(1, 1);
            c4 = cost(0, 2);
            c5 = cost(2, 0);
            c6 = cost(1, 2);
            c7 = cost(0, 3);
            c8 = cost(2, 1);
        }
        const std::int32_t straightA = Add(c7, c4);
        const std::int32_t bentA = Add(Add(Min(c4, c3), c6), -3);
        const std::int32_t pathA = straightA < bentA ? straightA : bentA;
        const std::int32_t scoreA = Add(Add(f1, pathA), biasA);
        const std::int32_t bentB = Add(Add(c6, c3), -3);
        const std::int32_t straightB = Add(Min(c3, c5), c8);
        const std::int32_t pathB = bentB < straightB ? bentB : straightB;
        const std::int32_t scoreB = Add(Add(pathB, f2), biasB);
        if (mirrored) {
            if (scoreA <= scoreB) {
                result = static_cast<std::uint32_t>(s.sextant);
                best = scoreA;
            } else {
                result = static_cast<std::uint32_t>(NextDirection(s.sextant));
                best = scoreB;
            }
        } else if (scoreA > scoreB) {
            result = static_cast<std::uint32_t>(s.sextant);
            best = scoreB;
        } else {
            result = static_cast<std::uint32_t>(NextDirection(s.sextant));
            best = scoreA;
        }
    } else {
        // Close to axis B: the directions of B - A (the one before the
        // sextant), axis A and axis B.
        if (s.turn == 0) biasC = Negate(s.art_cost);
        if (s.turn == 5) biasA = Negate(s.art_cost);
        if (s.turn == 4) biasB = Negate(s.art_cost);
        const std::int32_t g1 = freeCost(0, 1);
        const std::int32_t g2 = freeCost(-1, 1);
        const std::int32_t g3 = freeCost(1, 0);
        const std::int32_t h1 = cost(0, 2);
        const std::int32_t h2 = cost(-1, 2);
        const std::int32_t h3 = cost(1, 1);
        const std::int32_t h4 = cost(0, 3);
        const std::int32_t h5 = cost(1, 3);
        const std::int32_t h6 = cost(1, 2);
        const std::int32_t scoreR = Add(Add(Add(h5, h2), g2), biasB);
        const std::int32_t viaR = Add(Min(h1, h2), h5);
        const std::int32_t viaL = Add(Min(h1, h3), h6);
        const std::int32_t bent = viaR < viaL ? viaR : viaL;
        const std::int32_t straight = Add(Add(h4, h1), -3);
        const std::int32_t path = bent < straight ? bent : straight;
        const std::int32_t scoreA = Add(Add(path, g1), biasA);
        const std::int32_t scoreC = Add(Add(Add(h3, h6), g3), biasC);
        if (scoreA > scoreR) {
            if (scoreR < scoreC) {
                result = static_cast<std::uint32_t>(PreviousDirection(s.sextant));
                best = scoreR;
            } else {
                result = static_cast<std::uint32_t>(NextDirection(s.sextant));
                best = scoreC;
            }
        } else if (scoreA > scoreC) {
            result = static_cast<std::uint32_t>(NextDirection(s.sextant));
            best = scoreC;
        } else {
            result = static_cast<std::uint32_t>(s.sextant);
            best = scoreA;
        }
    }
    if (best >= kHopelessScore) {
        result |= kStepBlocked;
    }
    SetPathPhase(s, kPhaseFindPath);
    return result;
}

// Purpose: One step along an obstacle's edge (keeping a hand on the wall): the first free direction
// turning from the remembered one; when the counted steps are used up, the settler goes back to
// walking towards its waypoint.
std::uint32_t __fastcall Pathing_FollowEdge(CGameData* world, void*, Settler* settler, PathState* state) {
    PathState& s = *state;
    SetPathPhase(s, kPhaseFollowEdge);
    const std::int32_t x = settler->x;
    const std::int32_t y = settler->y;
    std::int32_t direction = settler->path_direction;
    std::int32_t next;
    if ((settler->path_mode & layout::kPathEdgeLeft) != 0) {
        int tries = 0;
        while (NeighbourCost(world, state, x, y, direction, 0, 1) >= kBlocked) {
            direction = PreviousDirection(direction);
            if (++tries >= kDirections) {
                direction = -1;
                break;
            }
        }
        next = NextDirection(direction);
    } else {
        int tries = 0;
        while (NeighbourCost(world, state, x, y, direction, 0, 1) >= kBlocked) {
            direction = NextDirection(direction);
            if (++tries >= kDirections) {
                direction = -1;
                break;
            }
        }
        next = PreviousDirection(direction);
    }
    std::uint32_t result;
    if (direction == -1 || NeighbourCost(world, state, s.x, s.y, direction, 0, 1) != 0) {
        result = kNoStep;
        settler->path_mode = SwitchPathMode(settler->path_mode, layout::kPathWalkLine);
    } else if (NeighbourCost(world, state, s.x, s.y, direction, 1, 1) < kBlocked) {
        result = static_cast<std::uint32_t>(direction);
        settler->path_direction = static_cast<std::uint8_t>(next);
        FinishEdgeStep(*settler);
    } else {
        result = Pathing_ResolveBlocker(world, nullptr, state, PathDirection(static_cast<std::uint32_t>(direction)));
        if ((result & kStepRandom) != 0) {
            settler->path_mode = kPathRestart;
            result = PathDirection(result);
        }
        if ((result & kPathSwap) != 0) {
            settler->path_direction = static_cast<std::uint8_t>(next);
            FinishEdgeStep(*settler);
        }
        if ((result & kPathWait) != 0) {
            settler->path_mode |= layout::kPathWaiting;
            settler->path_direction = static_cast<std::uint8_t>(PathDirection(result));
        }
    }
    SetPathPhase(s, kPhaseFindPath);
    return result;
}

// Purpose: One step of walking towards the settler's waypoint: picks the direction (by terrain cost
// when the waypoint is still far), tries it, and switches to walking around an obstacle when the way
// is blocked.
std::uint32_t __fastcall Pathing_WalkLine(CGameData* world, void*, Settler* settler, PathState* state) {
    PathState& s = *state;
    SetPathPhase(s, kPhaseWalkLine);
    s.dx = static_cast<std::int32_t>(settler->waypoint_x) - static_cast<std::int32_t>(settler->x);
    s.dy = static_cast<std::int32_t>(settler->waypoint_y) - static_cast<std::int32_t>(settler->y);
    s.abs_dx = Abs(s.dx);
    s.abs_dy = Abs(s.dy);
    // Far from the waypoint: choose by terrain cost; near it, or when that
    // finds every way blocked, just try the sextant's two directions.
    std::uint32_t result = Pathing_ChooseSextant(world, nullptr, state);
    if ((result & kTargetNear) == 0) {
        result = Pathing_ChooseStepByCost(world, nullptr, state);
    }
    if ((result & kStepBlocked) != 0) {  // kTargetNear or ChooseStepByCost's kStepBlocked
        result = Pathing_TryStep(world, nullptr, state);
    }
    if ((result & kStepRandom) != 0) {
        result = PathDirection(result);
    } else if ((result & kStepBlocked) != 0) {
        settler->path_mode = SwitchPathMode(settler->path_mode, layout::kPathStepOut);
        result = kNoStep;
    } else if ((result & kPathWait) != 0) {
        settler->path_mode |= layout::kPathWaiting;
        settler->path_direction = static_cast<std::uint8_t>(PathDirection(result));
    }
    SetPathPhase(s, kPhaseFindPath);
    return result;
}

namespace {

// A 16.16 coordinate's tile.
std::int32_t TileOf(std::int32_t fixed) {
    return fixed >> 16;
}

// Whether two 16.16 coordinates lie in the same tile.
bool SameTile(std::int32_t a, std::int32_t b) {
    return ((static_cast<std::uint32_t>(a) ^ static_cast<std::uint32_t>(b)) & 0xffff0000u) == 0;
}

// One step of the traced line: step A and step B alternate.
void AdvanceTrace(PathState& s, std::int32_t& px, std::int32_t& py) {
    if (s.step_toggle == 0) {
        px = Add(px, s.step_a_x);
        py = Add(py, s.step_a_y);
        s.step_toggle = 1;
    } else {
        px = Add(px, s.step_b_x);
        py = Add(py, s.step_b_y);
        s.step_toggle = 0;
    }
}

}  // namespace

// Purpose: Follows the straight line from the trace point (the target) back to the settler. If an
// obstacle is in the way, remembers the last free point before it and the blocked direction, moves
// the trace point to the first free tile behind the obstacle and returns 0x20; else 0.
std::uint32_t __fastcall Pathing_TraceLine(CGameData* world, void*, PathState* state) {
    PathState& s = *state;
    SetPathPhase(s, kPhaseTraceLine);
    bool hit = false;
    std::uint32_t result = kTraceClear;
    std::int32_t px = s.trace_x;
    std::int32_t py = s.trace_y;
    while (TileOf(px) != s.x || TileOf(py) != s.y) {
        const std::int32_t ox = px;
        const std::int32_t oy = py;
        AdvanceTrace(s, px, py);
        if (SameTile(ox, px) && SameTile(oy, py)) {
            continue;
        }
        if (Pathing_TileCost(world, nullptr, state, TileOf(px), TileOf(py), 0, 0, s.target_free) < kBlocked) {
            continue;
        }
        s.hit_direction =
            Pathing_DirectionOfStep(world, nullptr, TileOf(px) - TileOf(ox), TileOf(py) - TileOf(oy));
        hit = true;
        s.hit_x = ox;
        s.hit_y = oy;
        break;
    }
    SetPathPhase(s, kPhaseTraceBehind);
    if (hit) {
        // Move the trace point to the first free tile behind the obstacle
        // (or the settler's own tile).
        result = kTraceHit;
        while (TileOf(px) != s.x || TileOf(py) != s.y) {
            AdvanceTrace(s, px, py);
            if ((TileOf(px) == s.x && TileOf(py) == s.y) ||
                Pathing_TileCost(world, nullptr, state, TileOf(px), TileOf(py), 0, 0, s.target_free) < kBlocked) {
                s.trace_x = px;
                s.trace_y = py;
                break;
            }
        }
    }
    SetPathPhase(s, kPhasePlanLine);
    return result;
}

namespace {

// The first passable neighbour of (x, y), starting at `direction` and
// turning down (clockwise, "right wall") or up; -1 if none of the six.
std::int32_t FirstFreeDirection(CGameData* world, PathState* state, std::int32_t x, std::int32_t y,
                                std::int32_t direction, bool down) {
    for (int tries = 0; tries < kDirections; ++tries) {
        if (Pathing_TileCost(world, nullptr, state, StepX(x, direction), StepY(y, direction), 0, 0,
                             state->target_free) < kBlocked) {
            return direction;
        }
        direction = down ? PreviousDirection(direction) : NextDirection(direction);
    }
    return -1;
}

void LogWall(const GameText& format, const Settler& settler, std::int32_t x, std::int32_t y) {
    GameDebugLog(format, static_cast<std::uint32_t>(settler.art), static_cast<std::uint32_t>(settler.job), x, y);
}

}  // namespace

// Purpose: Finds a way around the obstacle TraceLine ran into: two walkers start at the last free
// point, one keeping its right hand on the wall and one its left, until one reaches the trace point
// behind the obstacle or the settler. Then the target becomes the point of that walk from which the
// settler sees furthest round the obstacle (0x40); 0x20 when a walker reaches the trace point at once
// (no detour needed); 0x80 when both walks fail.
std::uint32_t __fastcall Pathing_FollowRightWall(CGameData* world, void*, Settler* settler, PathState* state) {
    PathState& s = *state;
    std::uint32_t result = kWallNone;
    // No detours while the settler has retries left, or when the obstacle
    // lies beyond the trace point.
    if ((settler->path_mode & kPathRetries) != 0 ||
        Pathing_DistanceAlong(world, nullptr, state, TileOf(s.hit_x) - TileOf(s.trace_x),
                              TileOf(s.hit_y) - TileOf(s.trace_y)) >= 0) {
        result = kWallDetour;
    }
    SetPathPhase(s, kPhaseWallFirstRound);
    if (result == kWallNone) {
        // Up to two rounds of both walkers: does one of them reach the trace
        // point in the first round?
        std::int32_t ax = TileOf(s.hit_x), ay = TileOf(s.hit_y);
        std::int32_t bx = ax, by = ay;
        std::int32_t adir = s.hit_direction, bdir = s.hit_direction;
        std::int32_t count = 0;
        for (;;) {
            if (count >= 2) {
                break;  // result is 0 here
            }
            const std::int32_t d = FirstFreeDirection(world, state, ax, ay, adir, true);
            if (d == -1) {
                count = 2;
            } else {
                ax = StepX(ax, d);
                ay = StepY(ay, d);
                adir = NextDirection(d);
                if (ax == TileOf(s.trace_x) && ay == TileOf(s.trace_y)) {
                    result = kWallDirect;
                } else {
                    const std::int32_t e = FirstFreeDirection(world, state, bx, by, bdir, false);
                    bdir = e;
                    if (e == -1) {
                        count = 2;
                    } else {
                        bx = StepX(bx, e);
                        by = StepY(by, e);
                        bdir = PreviousDirection(e);
                        if (bx == TileOf(s.trace_x) && by == TileOf(s.trace_y)) {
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
    SetPathPhase(s, kPhaseWallWalk);
    if (result != kWallDirect) {
        // Both walkers go on until one reaches the trace point or the
        // settler; each remembers the point of its walk at the extreme angle
        // seen from the settler.
        result = kWallNone;
        std::int32_t ax = TileOf(s.hit_x), ay = TileOf(s.hit_y);
        std::int32_t bx = ax, by = ay;
        std::int32_t adir = s.hit_direction, bdir = s.hit_direction;
        std::int32_t lastA = kNoAngle, turnsA = 0, bestA = -255, bestAx = 0, bestAy = 0;
        // The left-wall walker's angle starts one turn lower.
        std::int32_t lastB = kNoAngle, turnsB = -kFullTurn, bestB = 255, bestBx = 0, bestBy = 0;
        s.angle_base = Pathing_Angle(world, nullptr, s.dx, s.dy);
        std::int32_t counter = 0;
        do {
            if (result != kWallNone && result != kWallFailed && result != kWallLeftStuck) {
                break;
            }
            ++counter;
            bool doB = true;
            if (result != kWallFailed) {
                // The right-wall walker (unless it is stuck).
                const std::int32_t d = FirstFreeDirection(world, state, ax, ay, adir, true);
                adir = d;
                if (d == -1) {
                    if (result == kWallLeftStuck) {
                        result = kWallBothStuck;
                        if (s.target_free == 0) {
                            LogWall(texts::kRightWallNoDirection, *settler, ax, ay);
                        }
                        doB = false;
                    } else {
                        result = kWallFailed;
                    }
                } else {
                    ax = StepX(ax, d);
                    ay = StepY(ay, d);
                    adir = NextDirection(d);
                    if (ax == TileOf(s.hit_x) && ay == TileOf(s.hit_y)) {  // back at the start
                        if (result == kWallLeftStuck) {
                            result = kWallBothStuck;
                            if (s.target_free == 0) {
                                LogWall(texts::kRightWallNoWay, *settler, ax, ay);
                            }
                            doB = false;
                        } else {
                            result = kWallFailed;
                        }
                    } else if ((ax == TileOf(s.trace_x) && ay == TileOf(s.trace_y)) || (ax == s.x && ay == s.y)) {
                        if (s.target_x == bestAx && s.target_y == bestAy && result == kWallLeftStuck &&
                            s.target_free == 0) {
                            LogWall(texts::kRightWallNoAngle, *settler, ax, ay);
                        }
                        s.target_x = bestAx;
                        s.target_y = bestAy;
                        result = kWallDetour;
                        doB = false;
                    } else {
                        const std::int32_t angle = Pathing_TrackAngle(world, nullptr, state, s.x - ax, s.y - ay,
                                                                      &lastA, &turnsA);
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
                const std::int32_t e = FirstFreeDirection(world, state, bx, by, bdir, false);
                bdir = e;
                if (e == -1) {
                    if (result == kWallFailed) {
                        result = kWallBothStuck;
                        if (s.target_free == 0) {
                            LogWall(texts::kLeftWallNoDirection, *settler, bx, by);
                        }
                    } else {
                        result = kWallLeftStuck;
                    }
                } else {
                    bx = StepX(bx, e);
                    by = StepY(by, e);
                    bdir = PreviousDirection(e);
                    if (bx == TileOf(s.hit_x) && by == TileOf(s.hit_y)) {  // back at the start
                        if (result == kWallFailed) {
                            result = kWallBothStuck;
                            if (s.target_free == 0) {
                                LogWall(texts::kLeftWallNoWay, *settler, bx, by);
                            }
                        } else {
                            result = kWallLeftStuck;
                        }
                    } else if ((bx == TileOf(s.trace_x) && by == TileOf(s.trace_y)) || (bx == s.x && by == s.y)) {
                        if (s.target_x == bestBx && s.target_y == bestBy && result == kWallFailed &&
                            s.target_free == 0) {
                            LogWall(texts::kLeftWallNoAngle, *settler, bx, by);
                        }
                        s.target_x = bestBx;
                        s.target_y = bestBy;
                        result = kWallDetour;
                    } else {
                        const std::int32_t angle = Pathing_TrackAngle(world, nullptr, state, s.x - bx, s.y - by,
                                                                      &lastB, &turnsB);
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
    SetPathPhase(s, kPhasePlanLine);
    return result;
}

// Purpose: Plans the next straight leg of a settler's way: a line from the target to the settler;
// if an obstacle blocks it, a point beside the obstacle becomes the intermediate target (several
// rounds); the end point becomes the settler's waypoint and the settler then walks there.
std::uint32_t __fastcall Pathing_PlanLine(CGameData* world, void*, Settler* settler, PathState* state) {
    PathState& s = *state;
    const std::uint32_t retries = settler->path_mode & kPathRetries;
    SetPathPhase(s, kPhasePlanLine);
    bool done = false;
    s.target_x = settler->target_x;
    s.target_y = settler->target_y;
    s.target_free = Pathing_TileCost(world, nullptr, state, s.target_x, s.target_y, 0, 0, 1) < kBlocked ? 1 : 0;
    std::int32_t counter = 0;
    std::uint32_t status = kTraceHit;
    while (status != kWallNone) {
        ++counter;
        // Too many rounds towards a free target tile: aim at the real target
        // as if it were occupied; too many of those: give up.
        if (s.target_free != 0 && counter >= kPlanRoundsFreeTarget) {
            s.target_free = 0;
            s.target_x = settler->target_x;
            s.target_y = settler->target_y;
            counter = 0;
        }
        if (s.target_free == 0 && counter >= kPlanRounds) {
            counter = 0;
            done = true;
        }
        status = kTraceHit;
        s.dx = static_cast<std::int32_t>(settler->x) - s.target_x;
        s.dy = static_cast<std::int32_t>(settler->y) - s.target_y;
        s.abs_dx = Abs(s.dx);
        s.abs_dy = Abs(s.dy);
        // The trace starts at the centre of the target tile (16.16).
        s.trace_y = static_cast<std::int32_t>((static_cast<std::uint32_t>(s.target_y) << 16) + kFixedHalf);
        s.trace_x = static_cast<std::int32_t>((static_cast<std::uint32_t>(s.target_x) << 16) + kFixedHalf);
        const std::int32_t direction = Pathing_DirectionOfDelta(world, nullptr, s.dx, s.dy);
        s.sextant = direction;
        // Per direction: the coefficients that split (dx, dy) into the two
        // axis components (0x6586ac) and the two axes (0x65870c).
        const std::int32_t* split = g_pathSplitTable[direction];
        s.along_a = Add(Mul(split[1], s.dy), Mul(split[0], s.dx));
        s.along_b = Add(Mul(split[3], s.dy), Mul(split[2], s.dx));
        const std::int32_t* axes = g_pathAxisTable[direction];
        s.axis_a_x = axes[0];
        s.axis_b_x = axes[1];
        s.axis_a_y = axes[2];
        s.axis_b_y = axes[3];
        Pathing_SetupLineStep(world, nullptr, state);
        if (done) {
            break;
        }
        bool stop = false;
        // kTraceHit from TraceLine and kWallDirect from FollowRightWall (both
        // 0x20) trace again; kWallDetour (0x40) plans from the new target.
        while (status == kTraceHit) {
            status = Pathing_TraceLine(world, nullptr, state);
            if (status != kTraceClear) {
                status = Pathing_FollowRightWall(world, nullptr, settler, state);
            }
            if (status == kWallFailed) {
                if (s.target_free != 0) {
                    s.target_free = 0;
                    s.target_x = settler->target_x;
                    s.target_y = settler->target_y;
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
    settler->waypoint_x = static_cast<std::uint16_t>(s.target_x);
    settler->waypoint_y = static_cast<std::uint16_t>(s.target_y);
    // One retry is used up.
    settler->path_mode = static_cast<std::uint8_t>((retries >= kPathOneRetry ? retries - kPathOneRetry : retries) |
                                                   layout::kPathWalkLine);
    SetPathPhase(s, kPhaseFindPath);
    return done ? kPlanGaveUp : 0;
}

namespace {

bool SameRegion(std::uint32_t sectorType, const Tile& a, const Tile& b) {
    switch (sectorType) {
        case 1:
            return a.area == b.area;
        case 2:
            return a.walk_region == b.walk_region;
        case 3:
            return a.wide_region == b.wide_region;
        default:
            return false;
    }
}

}  // namespace

// Purpose: The pathfinder's entry: decides in which direction a walking settler steps next (0..5,
// | 8 when it has to wait or take a fallback direction), or 0xff when its target lies in another
// region or no step is possible this tick.
std::uint32_t __fastcall Pathing_FindPath(CGameData* world, void*, std::uint32_t number) {
    Settler& settler = SettlerAt(world, number);
    PathState s;
    std::memset(&s, 0, sizeof(s));
    s.x = settler.x;
    s.y = settler.y;
    s.settler = static_cast<std::int32_t>(number);
    std::int32_t rounds = 0;
    const Tile& here = TileAt(world, s.x, s.y);
    s.walk_region = here.walk_region;
    s.area = here.area;
    s.wide_region = here.wide_region;
    constexpr std::int32_t kUnset = 0xff;  // not chosen yet
    s.axis_a_x = s.axis_b_x = s.axis_a_y = s.axis_b_y = kUnset;
    s.chosen = kUnset;
    s.sextant = kUnset;
    const std::uint32_t sector = CGameData_SettlerGroup(world, nullptr, number);
    s.sector_type = sector;
    constexpr std::int32_t kNoDirection = 1000;
    s.turn = settler.direction < kDirectionCount ? static_cast<std::int32_t>(settler.direction) : kNoDirection;
    s.art_cost = g_settlerTypeTurnCost[settler.art];  // 1, or 2 for a few types
    if (!SameRegion(sector, TileAt(world, settler.x, settler.y), TileAt(world, settler.target_x, settler.target_y))) {
        return kPathNoWay;
    }
    // Unlike SetPathPhase: one store, with the walk region in place of the area.
    volatile std::uint32_t& marker = g_pathPhase;
    marker = (((s.walk_region << 8) | sector) << 8) | kPhaseFindPath;
    settler.path_mode &= static_cast<std::uint8_t>(~layout::kPathWaiting);
    std::uint32_t result = kNoStep;
    constexpr std::int32_t kRounds = 3;
    while (rounds < kRounds) {
        ++rounds;
        // On the waypoint, or the waypoint lies in another region: plan anew.
        if (settler.x == settler.waypoint_x && settler.y == settler.waypoint_y) {
            settler.path_mode = SwitchPathMode(settler.path_mode, layout::kPathPlanLine);
        }
        if ((settler.path_mode & layout::kPathPlanLine) == 0 &&
            !SameRegion(sector, TileAt(world, settler.x, settler.y),
                        TileAt(world, settler.waypoint_x, settler.waypoint_y))) {
            settler.path_mode = SwitchPathMode(settler.path_mode, layout::kPathPlanLine);
        }
        // The modes run in this order; each may switch to a later one.
        if ((settler.path_mode & layout::kPathPlanLine) != 0) {
            result = Pathing_PlanLine(world, nullptr, &settler, &s);
            if (result == kPlanGaveUp) {
                marker = 0;
                return kPathNoWay;
            }
        }
        if ((settler.path_mode & layout::kPathWalkLine) != 0) {
            result = Pathing_WalkLine(world, nullptr, &settler, &s);
        }
        if ((settler.path_mode & layout::kPathStepOut) != 0) {
            result = Pathing_StartEdgeWalk(world, nullptr, &settler, &s);
        }
        if ((settler.path_mode & layout::kPathFollowEdge) != 0) {
            result = Pathing_FollowEdge(world, nullptr, &settler, &s);
        }
        if (result != kNoStep) {
            marker = 0;
            return result;
        }
    }
    // Three rounds without a step: head straight for the waypoint (or the
    // target when standing on the waypoint), marked as a fallback (| 8).
    if (s.x == settler.waypoint_x && s.y == settler.waypoint_y) {
        return static_cast<std::uint32_t>(
                   Pathing_DirectionOfDelta(world, nullptr, settler.target_x - s.x, settler.target_y - s.y)) |
               kPathWait;
    }
    return static_cast<std::uint32_t>(
               Pathing_DirectionOfDelta(world, nullptr, settler.waypoint_x - s.x, settler.waypoint_y - s.y)) |
           kPathWait;
}

S3RE_HOOK(0x004a36a0, Pathing_TileCost, TileCostFn, Original_Pathing_TileCost, Pathing_TileCost);
S3RE_HOOK(0x004a3870, Pathing_SectorTileCost, StateTileFn, Original_Pathing_SectorTileCost, Pathing_SectorTileCost);
S3RE_HOOK(0x004a3940, Pathing_FreeTileCost, StateTileFn, Original_Pathing_FreeTileCost, Pathing_FreeTileCost);
S3RE_HOOK(0x004a3a40, Pathing_DirectionOfDelta, DeltaFn, Original_Pathing_DirectionOfDelta,
          Pathing_DirectionOfDelta);
S3RE_HOOK(0x004a4b00, Pathing_DirectionOfStep, DeltaFn, Original_Pathing_DirectionOfStep, Pathing_DirectionOfStep);
S3RE_HOOK(0x004a4860, Pathing_DistanceAlong, StateTileFn, Original_Pathing_DistanceAlong, Pathing_DistanceAlong);
S3RE_HOOK(0x004a49d0, Pathing_Angle, DeltaFn, Original_Pathing_Angle, Pathing_Angle);
S3RE_HOOK(0x004a48f0, Pathing_TrackAngle, TrackAngleFn, Original_Pathing_TrackAngle, Pathing_TrackAngle);
S3RE_HOOK(0x004a23e0, Pathing_ChooseSextant, StateFn, Original_Pathing_ChooseSextant, Pathing_ChooseSextant);
S3RE_HOOK(0x004a3d30, Pathing_SetupLineStep, decltype(&Pathing_SetupLineStep), Original_Pathing_SetupLineStep, Pathing_SetupLineStep);
S3RE_HOOK(0x004a2ec0, Pathing_StepOut, StateFn, Original_Pathing_StepOut, Pathing_StepOut);
S3RE_HOOK(0x004a2f70, Pathing_CompareEdges, SettlerStateFn, Original_Pathing_CompareEdges, Pathing_CompareEdges);
S3RE_HOOK(0x004a2e20, Pathing_StartEdgeWalk, SettlerStateFn, Original_Pathing_StartEdgeWalk, Pathing_StartEdgeWalk);
S3RE_HOOK(0x004a33d0, Pathing_ResolveBlocker, ResolveFn, Original_Pathing_ResolveBlocker, Pathing_ResolveBlocker);
S3RE_HOOK(0x004a2c70, Pathing_TryStep, StateFn, Original_Pathing_TryStep, Pathing_TryStep);
S3RE_HOOK(0x004a2660, Pathing_ChooseStepByCost, StateFn, Original_Pathing_ChooseStepByCost,
          Pathing_ChooseStepByCost);
S3RE_HOOK(0x004a3170, Pathing_FollowEdge, SettlerStateFn, Original_Pathing_FollowEdge, Pathing_FollowEdge);
S3RE_HOOK(0x004a22f0, Pathing_WalkLine, SettlerStateFn, Original_Pathing_WalkLine, Pathing_WalkLine);
S3RE_HOOK(0x004a3e30, Pathing_TraceLine, StateFn, Original_Pathing_TraceLine, Pathing_TraceLine);
S3RE_HOOK(0x004a4050, Pathing_FollowRightWall, SettlerStateFn, Original_Pathing_FollowRightWall,
          Pathing_FollowRightWall);
S3RE_HOOK(0x004a3ab0, Pathing_PlanLine, SettlerStateFn, Original_Pathing_PlanLine, Pathing_PlanLine);
S3RE_HOOK(0x004a1ee0, Pathing_FindPath, FindPathFn, Original_Pathing_FindPath, Pathing_FindPath);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

// The whole world (settler records and the reciprocal table).
constexpr std::size_t kFullWorld = sizeof(CGameData);
constexpr std::int32_t kTestMin = 8;
constexpr std::int32_t kTestMax = 760;

volatile std::uint32_t& PathPhase() {
    return g_pathPhase;
}

// A random state for a position in kTestMin..kTestMax; region values small
// so that the tiles prepared by PrepareTiles match them often.
PathState RandomState(test::Context& ctx) {
    PathState s;
    ctx.rng().Fill(&s, sizeof(s));
    s.x = ctx.rng().Range(kTestMin, kTestMax);
    s.y = ctx.rng().Range(kTestMin, kTestMax);
    s.walk_region = ctx.rng().Chance(1, 20) ? ctx.rng().Next32() : ctx.rng().Below(3);
    s.area = ctx.rng().Chance(1, 20) ? ctx.rng().Next32() : ctx.rng().Below(3);
    s.wide_region = ctx.rng().Chance(1, 20) ? ctx.rng().Next32() : ctx.rng().Below(3);
    s.sector_type = 1 + ctx.rng().Below(3);
    s.sextant = static_cast<std::int32_t>(ctx.rng().Below(6));
    s.turn = ctx.rng().Chance(1, 5) ? 1000 : static_cast<std::int32_t>(ctx.rng().Below(6));
    return s;
}

// Tiles within `radius` of (x, y): regions 0..2, settlers mostly absent,
// some with walking, idle or other jobs.
void PrepareTiles(test::Context& ctx, test::WorldPair& worlds, std::int32_t x, std::int32_t y, std::int32_t radius) {
    static constexpr std::uint16_t kJobs[] = {1, 0x37, 2, 0x16d, 4, 5, 0x100};
    for (std::int32_t dx = -radius; dx <= radius; ++dx) {
        for (std::int32_t dy = -radius; dy <= radius; ++dy) {
            const std::int32_t tx = x + dx;
            const std::int32_t ty = y + dy;
            if (tx < 0 || ty < 0 || tx >= 768 || ty >= 768) {
                continue;
            }
            const auto walk = static_cast<std::uint8_t>(ctx.rng().Below(3) == 0 ? 1 : 0);
            const auto area = static_cast<std::uint16_t>(ctx.rng().Below(3) == 0 ? 1 : 0);
            const auto wide = static_cast<std::uint16_t>(ctx.rng().Below(3) == 0 ? 1 : 0);
            // Settler numbers stay below 32000 (larger ones would lie past the
            // test world's end).
            const std::uint16_t settler =
                ctx.rng().Chance(2, 3) ? 0 : static_cast<std::uint16_t>(1 + ctx.rng().Below(31999));
            const std::uint16_t job = kJobs[ctx.rng().Below(7)];
            worlds.Both([&](CGameData* w) {
                Tile& tile = w->tiles[tx][ty];
                tile.walk_region = walk;
                tile.area = area;
                tile.wide_region = wide;
                tile.settler = settler;
                if (settler != 0) {
                    SettlerAt(w, settler).job = static_cast<SettlerJob>(job);
                }
            });
        }
    }
}

// Runs `call(world, state)` with the original's and our function on equal
// worlds and states; compares EAX, the state, the phase marker and (every
// `checkEvery` cases) the worlds.
template <typename Call>
bool RunPathCase(test::Context& ctx, test::WorldPair& worlds, const PathState& start, Call call, int i,
                 int checkEvery) {
    PathState a = start;
    PathState b = start;
    volatile std::uint32_t& phase = PathPhase();
    const std::uint32_t saved = phase;
    phase = 0x5a5a5a5a;
    const std::int32_t expected = call(true, worlds.original(), &a);
    const std::uint32_t phaseA = phase;
    phase = 0x5a5a5a5a;
    const std::int32_t actual = call(false, worlds.ours(), &b);
    const std::uint32_t phaseB = phase;
    phase = saved;
    bool ok = S3RE_EXPECT_EQ(expected, actual);
    ok = ok && S3RE_EXPECT_EQ(phaseA, phaseB);
    ok = ok && ctx.ExpectMemEq(&a, &b, sizeof(a), "original state", "our state", __FILE__, __LINE__);
    ok = ok && (i % checkEvery != checkEvery - 1 || worlds.Checkpoint(ctx));
    if (!ok) {
        ctx.Fail(__FILE__, __LINE__, "  case %d: position (%d, %d), sector type %u", i, start.x, start.y,
                 start.sector_type);
    }
    return ok;
}

void CompareTileCosts(test::Context& ctx, TileCostFn tileCost, StateTileFn sectorCost, StateTileFn freeCost,
                      int cases) {
    test::WorldPair worlds(ctx, kFullWorld);
    for (int i = 0; i < cases; ++i) {
        const PathState s = RandomState(ctx);
        if (i % 4 == 0) {
            PrepareTiles(ctx, worlds, s.x, s.y, 2);
        }
        const std::int32_t x = s.x + ctx.rng().Range(-2, 2);
        const std::int32_t y = s.y + ctx.rng().Range(-2, 2);
        const std::uint32_t flags = ctx.rng().Next32();
        const int which = static_cast<int>(ctx.rng().Below(3));
        const bool ok = RunPathCase(
            ctx, worlds, s,
            [&](bool original, CGameData* w, PathState* state) {
                switch (which) {
                    case 0:
                        return (original ? Original_Pathing_TileCost : tileCost)(
                            w, nullptr, state, x, y, flags & 0x1ff, (flags >> 9) & 0x1ff, (flags >> 18) & 0x1ff);
                    case 1:
                        return (original ? Original_Pathing_SectorTileCost : sectorCost)(w, nullptr, state, x, y);
                    default:
                        return (original ? Original_Pathing_FreeTileCost : freeCost)(w, nullptr, state, x, y);
                }
            },
            i, 4096);
        if (!ok) {
            return;
        }
    }
    S3RE_EXPECT(worlds.Checkpoint(ctx));
}

std::int32_t RandomDelta(test::Context& ctx) {
    switch (ctx.rng().Below(4)) {
        case 0:
            return ctx.rng().Range(-3, 3);
        case 1:
            return ctx.rng().Range(-40, 40);
        case 2:
            return ctx.rng().Range(-767, 767);
        default:
            return ctx.rng().Range(-200000, 200000);
    }
}

// Angle's index into the 768-entry reciprocal table is max(|dx|, |dy|).
std::int32_t RandomAngleDelta(test::Context& ctx) {
    return ctx.rng().Chance(1, 2) ? ctx.rng().Range(-40, 40) : ctx.rng().Range(-767, 767);
}

// The direction functions and Angle (no state; (0, 0) asserts and is left
// out).
void CompareDeltaFns(test::Context& ctx, DeltaFn ofDelta, DeltaFn ofStep, DeltaFn angle, int cases) {
    test::WorldBuffer world(kFullWorld);
    ctx.rng().Fill(world.data(), world.size());
    CGameData* w = world.world();
    for (std::int32_t i = 1; i < 768; ++i) {
        w->reciprocal[i] = 0x10000 / i;
    }
    for (int i = 0; i < cases; ++i) {
        std::int32_t dx = RandomDelta(ctx);
        std::int32_t dy = RandomDelta(ctx);
        if (dx == 0 && dy == 0) {
            dx = 1;
        }
        std::int32_t ax = RandomAngleDelta(ctx);
        const std::int32_t ay = RandomAngleDelta(ctx);
        if (ax == 0 && ay == 0) {
            ax = -1;
        }
        const std::int32_t sx = ctx.rng().Range(-1, 1);
        const std::int32_t sy = ctx.rng().Range(-1, 1);
        const bool ok = S3RE_EXPECT_EQ(Original_Pathing_DirectionOfDelta(w, nullptr, dx, dy), ofDelta(w, nullptr, dx, dy)) &&
                        S3RE_EXPECT_EQ(Original_Pathing_DirectionOfStep(w, nullptr, sx, sy), ofStep(w, nullptr, sx, sy)) &&
                        S3RE_EXPECT_EQ(Original_Pathing_Angle(w, nullptr, ax, ay), angle(w, nullptr, ax, ay));
        if (!ok) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: (%d, %d), step (%d, %d)", i, dx, dy, sx, sy);
            return;
        }
    }
}

// The functions on a state alone: DistanceAlong, TrackAngle, ChooseSextant,
// SetupLineStep.
void CompareStateFns(test::Context& ctx, StateTileFn distanceAlong, TrackAngleFn trackAngle, StateFn chooseSextant,
                     StateFn setupLineStep, int cases) {
    test::WorldPair worlds(ctx, kFullWorld);
    worlds.Both([](CGameData* w) {
        for (std::int32_t i = 1; i < 768; ++i) {
            w->reciprocal[i] = 0x10000 / i;
        }
    });
    for (int i = 0; i < cases; ++i) {
        PathState s = RandomState(ctx);
        s.dx = RandomDelta(ctx);
        s.dy = RandomDelta(ctx);
        if (s.dx == 0 && s.dy == 0) {
            s.dy = -1;
        }
        s.abs_dx = ctx.rng().Chance(1, 2) ? Abs(s.dx) : ctx.rng().Range(-1, 5);
        s.abs_dy = ctx.rng().Chance(1, 2) ? Abs(s.dy) : ctx.rng().Range(-1, 5);
        s.along_a = ctx.rng().Range(0, 300);
        s.along_b = ctx.rng().Range(0, 300);
        if (ctx.rng().Chance(1, 4)) {
            s.along_a = s.along_b;
        }
        if (s.along_a == 0 && s.along_b == 0) {
            s.along_b = 1;
        }
        const int which = static_cast<int>(ctx.rng().Below(4));
        s.angle_base = ctx.rng().Chance(1, 2) ? 0 : static_cast<std::int32_t>(ctx.rng().Below(0x80000));
        const bool tracking = which == 1;
        const std::int32_t a = tracking ? RandomAngleDelta(ctx) : RandomDelta(ctx);
        const std::int32_t b = tracking ? RandomAngleDelta(ctx) : RandomDelta(ctx);
        std::int32_t lastStart = ctx.rng().Chance(1, 5) ? 0x7fffffff : static_cast<std::int32_t>(ctx.rng().Below(0x80000));
        std::int32_t turnsStart = static_cast<std::int32_t>(ctx.rng().Below(5)) * 0x80000 - 0x100000;
        std::int32_t lastA = lastStart, lastB = lastStart, turnsA = turnsStart, turnsB = turnsStart;
        const bool ok = RunPathCase(
            ctx, worlds, s,
            [&](bool original, CGameData* w, PathState* state) -> std::int32_t {
                switch (which) {
                    case 0:
                        return (original ? Original_Pathing_DistanceAlong : distanceAlong)(w, nullptr, state, a, b);
                    case 1:
                        return (original ? Original_Pathing_TrackAngle : trackAngle)(
                            w, nullptr, state, a == 0 && b == 0 ? 1 : a, b, original ? &lastA : &lastB,
                            original ? &turnsA : &turnsB);
                    case 2:
                        return static_cast<std::int32_t>(
                            (original ? Original_Pathing_ChooseSextant : chooseSextant)(w, nullptr, state));
                    default:
                        (original ? decltype(setupLineStep){test::AnyFunction(Original_Pathing_SetupLineStep)} : setupLineStep)(w, nullptr, state);
                        return 0;
                }
            },
            i, 100000);
        if (!ok || !S3RE_EXPECT_EQ(lastA, lastB) || !S3RE_EXPECT_EQ(turnsA, turnsB)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, function %d", i, which);
            return;
        }
    }
}

// Batch 2: the walking helpers on a prepared neighbourhood.

// Every tile's settler number below 32000 and every settler's path
// direction 0..5 (both worlds equally), so that chains of settlers
// (ResolveBlocker) stay inside the test world.
void SanitizeWorld(test::Context& ctx, test::WorldPair& worlds) {
    CGameData* a = worlds.original();
    CGameData* b = worlds.ours();
    for (std::uint32_t x = 0; x < layout::kMapRowTiles; ++x) {
        for (std::uint32_t y = 0; y < layout::kMapRowTiles; ++y) {
            const auto settler = static_cast<std::uint16_t>(ctx.rng().Chance(1, 2) ? 0 : ctx.rng().Below(32000));
            a->tiles[x][y].settler = settler;
            b->tiles[x][y].settler = settler;
        }
    }
    for (std::uint32_t n = 0; n < 32000; ++n) {
        const auto direction = static_cast<std::uint8_t>(ctx.rng().Below(6));
        a->settlers[n].path_direction = direction;
        b->settlers[n].path_direction = direction;
    }
}

struct WalkCase {
    PathState state;
    std::uint32_t settler;
};

// A settler at a random position with a prepared neighbourhood (radius 7)
// and a matching state, as FindPath would set it up.
WalkCase PrepareWalkCase(test::Context& ctx, test::WorldPair& worlds) {
    WalkCase c;
    PathState& s = c.state;
    s = RandomState(ctx);
    s.x = ctx.rng().Range(16, 750);
    s.y = ctx.rng().Range(16, 750);
    s.walk_region = ctx.rng().Chance(1, 30) ? 1 : 0;
    s.area = ctx.rng().Chance(1, 30) ? 1 : 0;
    s.wide_region = ctx.rng().Chance(1, 30) ? 1 : 0;
    PrepareTiles(ctx, worlds, s.x, s.y, 7);
    c.settler = 1 + ctx.rng().Below(31998);
    s.settler = static_cast<std::int32_t>(c.settler);
    const std::int32_t sextant = static_cast<std::int32_t>(ctx.rng().Below(6));
    s.sextant = ctx.rng().Chance(1, 50) ? static_cast<std::int32_t>(ctx.rng().Below(8)) : sextant;
    const std::int32_t axisA = (sextant + 1) % 6;
    s.axis_a_x = ctx.rng().Chance(1, 20) ? ctx.rng().Range(-1, 1) : g_directionDx[axisA];
    s.axis_a_y = ctx.rng().Chance(1, 20) ? ctx.rng().Range(-1, 1) : g_directionDy[axisA];
    s.axis_b_x = g_directionDx[sextant];
    s.axis_b_y = g_directionDy[sextant];
    s.along_a = ctx.rng().Chance(1, 5) ? 0 : ctx.rng().Range(0, 30);
    s.along_b = ctx.rng().Chance(1, 5) ? 0 : ctx.rng().Range(0, 30);
    s.chosen = static_cast<std::int32_t>(ctx.rng().Below(6));
    s.probe_x = s.x + ctx.rng().Range(-3, 3);
    s.probe_y = s.y + ctx.rng().Range(-3, 3);
    s.art_cost = 1 + static_cast<std::int32_t>(ctx.rng().Below(2));
    // Never the position itself (ChooseSextant asserts on (0, 0); FindPath
    // plans a new line before that).
    std::int32_t wdx = ctx.rng().Range(-9, 9);
    const std::int32_t wdy = ctx.rng().Range(-9, 9);
    if (wdx == 0 && wdy == 0) {
        wdx = 1;
    }
    const auto waypointX = static_cast<std::uint16_t>(s.x + wdx);
    const auto waypointY = static_cast<std::uint16_t>(s.y + wdy);
    const auto mode = static_cast<std::uint8_t>(ctx.rng().Below(256));
    const auto steps = static_cast<std::uint8_t>(ctx.rng().Below(5));
    const auto direction = static_cast<std::uint8_t>(ctx.rng().Below(6));
    const std::int32_t x = s.x, y = s.y;
    const std::uint32_t n = c.settler;
    // Sometimes a queue of walking settlers: two neighbours that lead back
    // to this settler (count 2 in ResolveBlocker) or a ring of three.
    const std::uint32_t queue = ctx.rng().Below(5);
    const std::int32_t qd = static_cast<std::int32_t>(ctx.rng().Below(6));
    const auto a = static_cast<std::uint16_t>(1 + ctx.rng().Below(31998));
    const auto b = static_cast<std::uint16_t>(1 + ctx.rng().Below(31998));
    const auto modeA = static_cast<std::uint8_t>(ctx.rng().Below(256) | 0x20);
    const auto modeB = static_cast<std::uint8_t>(ctx.rng().Below(256) | 0x20);
    const auto areaA = static_cast<std::uint16_t>(ctx.rng().Chance(1, 4) ? 1 : 0);
    const auto stepsA = static_cast<std::uint8_t>(ctx.rng().Below(3));
    worlds.Both([&](CGameData* w) {
        Settler& settler = w->settlers[n];
        settler.x = static_cast<std::uint16_t>(x);
        settler.y = static_cast<std::uint16_t>(y);
        settler.waypoint_x = waypointX;
        settler.waypoint_y = waypointY;
        settler.path_mode = mode;
        settler.path_steps = steps;
        settler.path_direction = direction;
        settler.job = SettlerJob::StepAside;
        w->tiles[x][y].settler = static_cast<std::uint16_t>(n);
        if (queue == 1 && a != n) {
            // Neighbour in direction qd walks back to (x, y).
            Tile& t = w->tiles[x + g_directionDx[qd]][y + g_directionDy[qd]];
            t.settler = a;
            t.area = areaA;
            w->settlers[a].job = SettlerJob::StepAside;
            w->settlers[a].path_mode = modeA;
            w->settlers[a].path_direction = static_cast<std::uint8_t>((qd + 3) % 6);
            w->settlers[a].path_steps = stepsA;
        } else if (queue == 3) {
            // The settler itself on the neighbour tile (a queue of length 1).
            w->tiles[x + g_directionDx[qd]][y + g_directionDy[qd]].settler = static_cast<std::uint16_t>(n);
        } else if (queue == 2 && a != n && b != n && a != b) {
            // A ring of three: (x, y) -> qd -> qd + 2 -> qd + 4 = back.
            const std::int32_t ax = x + g_directionDx[qd], ay = y + g_directionDy[qd];
            const std::int32_t d2 = (qd + 2) % 6;
            Tile& ta = w->tiles[ax][ay];
            ta.settler = a;
            w->settlers[a].job = SettlerJob::BeekeeperWalkHomeLoaded;
            w->settlers[a].path_mode = modeA;
            w->settlers[a].path_direction = static_cast<std::uint8_t>(d2);
            Tile& tb = w->tiles[ax + g_directionDx[d2]][ay + g_directionDy[d2]];
            tb.settler = b;
            w->settlers[b].job = SettlerJob::StepAside;
            w->settlers[b].path_mode = modeB;
            w->settlers[b].path_direction = static_cast<std::uint8_t>((qd + 4) % 6);
        }
    });
    return c;
}


struct WalkFns {
    StateFn stepOut;
    SettlerStateFn compareEdges;
    SettlerStateFn startEdgeWalk;
    ResolveFn resolveBlocker;
    StateFn tryStep;
    StateFn chooseStepByCost;
    SettlerStateFn followEdge;
    SettlerStateFn walkLine;
};

void CompareWalkFns(test::Context& ctx, const WalkFns& fns, int cases) {
    test::WorldPair worlds(ctx, kFullWorld);
    worlds.Both([](CGameData* w) { w->map_size = 768; });
    SanitizeWorld(ctx, worlds);
    const std::size_t settlersOffset = offsetof(CGameData, settlers);
    for (int i = 0; i < cases; ++i) {
        const WalkCase c = PrepareWalkCase(ctx, worlds);
        if (ctx.rng().Chance(1, 20)) {
            const std::uint32_t size = ctx.rng().Chance(1, 2) ? 768 : static_cast<std::uint32_t>(c.state.x + 1);
            worlds.Both([&](CGameData* w) { w->map_size = size; });
        }
        const int which = static_cast<int>(ctx.rng().Below(8));
        const std::uint32_t direction = ctx.rng().Below(6);
        const std::uint32_t n = c.settler;
        const bool ok = RunPathCase(
            ctx, worlds, c.state,
            [&](bool original, CGameData* w, PathState* state) -> std::int32_t {
                Settler* settler = &w->settlers[n];
                std::uint32_t r = 0;
                switch (which) {
                    case 0:
                        r = (original ? Original_Pathing_StepOut : fns.stepOut)(w, nullptr, state);
                        break;
                    case 1:
                        r = (original ? Original_Pathing_CompareEdges : fns.compareEdges)(w, nullptr, settler, state);
                        break;
                    case 2:
                        r = (original ? Original_Pathing_StartEdgeWalk : fns.startEdgeWalk)(w, nullptr, settler, state);
                        break;
                    case 3:
                        r = (original ? Original_Pathing_ResolveBlocker : fns.resolveBlocker)(w, nullptr, state, direction);
                        break;
                    case 4:
                        r = (original ? Original_Pathing_TryStep : fns.tryStep)(w, nullptr, state);
                        break;
                    case 5:
                        r = (original ? Original_Pathing_ChooseStepByCost : fns.chooseStepByCost)(w, nullptr, state);
                        break;
                    case 6:
                        r = (original ? Original_Pathing_FollowEdge : fns.followEdge)(w, nullptr, settler, state);
                        break;
                    default:
                        r = (original ? Original_Pathing_WalkLine : fns.walkLine)(w, nullptr, settler, state);
                        break;
                }
                return static_cast<std::int32_t>(r);
            },
            i, 1000);
        bool same = worlds.SameField(ctx, [&](CGameData* w) -> auto& { return w->settlers[n]; });
        for (std::int32_t dx = -3; dx <= 3 && same; ++dx) {
            for (std::int32_t dy = -3; dy <= 3 && same; ++dy) {
                const std::uint16_t other = worlds.original()->tiles[c.state.x + dx][c.state.y + dy].settler;
                same = worlds.SameField(ctx, [&](CGameData* w) -> auto& { return w->settlers[other]; });
            }
        }
        if (!ok || !same || (i % 64 == 63 && !worlds.Same(ctx, settlersOffset, 32000 * sizeof(Settler))) ||
            !worlds.SameField(ctx, [](CGameData* w) -> auto& { return w->random_state; })) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, function %d, settler %u", i, which, n);
            return;
        }
    }
    S3RE_EXPECT(worlds.Checkpoint(ctx));
}

const WalkFns kOurWalkFns = {&Pathing_StepOut,      &Pathing_CompareEdges,      &Pathing_StartEdgeWalk,
                             &Pathing_ResolveBlocker, &Pathing_TryStep,          &Pathing_ChooseStepByCost,
                             &Pathing_FollowEdge,   &Pathing_WalkLine};

// Wrong: the edge walk's step counter is not decreased.
std::uint32_t __fastcall WrongFollowEdge(CGameData* world, void*, Settler* settler, PathState* state) {
    const std::uint8_t steps = settler->path_steps;
    const std::uint8_t mode = settler->path_mode;
    const std::uint32_t result = Pathing_FollowEdge(world, nullptr, settler, state);
    if (settler->path_steps == static_cast<std::uint8_t>(steps - 1)) {
        settler->path_steps = steps;
        settler->path_mode = mode;
    }
    return result;
}

// Wrong: a ring of three settlers is treated like a pair.
std::uint32_t __fastcall WrongResolveBlocker(CGameData* world, void*, PathState* state, std::uint32_t direction) {
    const std::uint32_t result = Pathing_ResolveBlocker(world, nullptr, state, direction);
    return (result & 0x40) != 0 ? (direction | 0x10) : result;
}

// Batch 3: whole paths on a window with obstacles.

constexpr std::int32_t kWindow = 24;

// A free window of radius kWindow around (cx, cy) (regions 0, a tenth of
// the tiles with settlers) with up to five obstacles (regions 1): lines and
// discs. Tiles around the window keep their random regions, which almost
// never match, so they act as a wall.
void PrepareObstacleWindow(test::Context& ctx, test::WorldPair& worlds, std::int32_t cx, std::int32_t cy) {
    static constexpr std::uint16_t kJobs[] = {1, 0x37, 2, 0x16d, 4, 5};
    static constexpr std::uint8_t kTerrains[] = {0x10, 0x12, 0x13, 0x18, 0x1c, 0x16, 0x05, 0x20, 0x30};
    for (std::int32_t dx = -kWindow; dx <= kWindow; ++dx) {
        for (std::int32_t dy = -kWindow; dy <= kWindow; ++dy) {
            const std::int32_t x = cx + dx, y = cy + dy;
            const std::uint16_t settler = ctx.rng().Chance(1, 10) ? static_cast<std::uint16_t>(1 + ctx.rng().Below(31998)) : 0;
            const std::uint16_t job = kJobs[ctx.rng().Below(6)];
            const std::uint8_t mode = static_cast<std::uint8_t>(ctx.rng().Below(256));
            const std::uint8_t terrain = kTerrains[ctx.rng().Below(9)];
            worlds.Both([&](CGameData* w) {
                Tile& t = w->tiles[x][y];
                t.walk_region = 0;
                t.area = 0;
                t.wide_region = 0;
                t.settler = settler;
                t.terrain = terrain;
                if (settler != 0) {
                    w->settlers[settler].job = static_cast<SettlerJob>(job);
                    w->settlers[settler].path_mode = mode;
                }
            });
        }
    }
    const std::uint32_t obstacles = ctx.rng().Below(6);
    for (std::uint32_t k = 0; k < obstacles; ++k) {
        const std::int32_t ox = cx + ctx.rng().Range(-kWindow + 4, kWindow - 4);
        const std::int32_t oy = cy + ctx.rng().Range(-kWindow + 4, kWindow - 4);
        auto block = [&](std::int32_t x, std::int32_t y) {
            if (std::abs(x - cx) > kWindow || std::abs(y - cy) > kWindow) {
                return;
            }
            worlds.Both([&](CGameData* w) {
                Tile& t = w->tiles[x][y];
                t.walk_region = 1;
                t.area = 1;
                t.wide_region = 1;
            });
        };
        if (ctx.rng().Chance(1, 2)) {
            const std::int32_t direction = static_cast<std::int32_t>(ctx.rng().Below(6));
            const std::int32_t length = ctx.rng().Range(3, 18);
            const std::int32_t side = static_cast<std::int32_t>(ctx.rng().Below(6));
            const bool thick = ctx.rng().Chance(1, 2);
            for (std::int32_t i = -length / 2; i <= length / 2; ++i) {
                const std::int32_t x = ox + i * g_directionDx[direction], y = oy + i * g_directionDy[direction];
                block(x, y);
                if (thick) {
                    block(x + g_directionDx[side], y + g_directionDy[side]);
                }
            }
        } else {
            const std::int32_t r = ctx.rng().Range(1, 4);
            for (std::int32_t dx = -r; dx <= r; ++dx) {
                for (std::int32_t dy = -r; dy <= r; ++dy) {
                    if (std::abs(dx) + std::abs(dy) <= r + 1) {
                        block(ox + dx, oy + dy);
                    }
                }
            }
        }
    }
}

struct PathCase {
    std::uint32_t settler;
    std::int32_t x, y;
};

// Settler n in the middle of a prepared window, with a target in the
// window (sometimes on an obstacle) and a waypoint state as the walking
// jobs leave it.
PathCase PreparePathCase(test::Context& ctx, test::WorldPair& worlds) {
    PathCase c;
    c.x = ctx.rng().Range(40, 720);
    c.y = ctx.rng().Range(40, 720);
    PrepareObstacleWindow(ctx, worlds, c.x, c.y);
    c.settler = 1 + ctx.rng().Below(31998);
    std::int32_t tx = c.x + ctx.rng().Range(-20, 20);
    const std::int32_t ty = c.y + ctx.rng().Range(-20, 20);
    if (tx == c.x && ty == c.y) {
        tx += 1;
    }
    const bool freeTarget = ctx.rng().Chance(4, 5);
    const std::int32_t wx = ctx.rng().Chance(1, 2) ? c.x : c.x + ctx.rng().Range(-8, 8);
    const std::int32_t wy = ctx.rng().Chance(1, 2) ? c.y : c.y + ctx.rng().Range(-8, 8);
    // Path modes FindPath can meet at its start: 4 (StartEdgeWalk) only ever
    // comes from WalkLine in the same round (StepOut would read the state's
    // unset sextant 0xff otherwise, the original too).
    static constexpr std::uint8_t kModes[] = {layout::kPathPlanLine, layout::kPathWalkLine, layout::kPathFollowEdge,
                                              layout::kPathFollowEdge | layout::kPathEdgeLeft};
    const std::uint8_t mode = static_cast<std::uint8_t>(kModes[ctx.rng().Below(4)] | (ctx.rng().Below(4) << 6) |
                                                        (ctx.rng().Chance(1, 4) ? layout::kPathWaiting : 0));
    const std::uint8_t steps = static_cast<std::uint8_t>(ctx.rng().Below(5));
    const std::uint8_t direction = static_cast<std::uint8_t>(ctx.rng().Below(6));
    const std::uint32_t facing = ctx.rng().Chance(1, 10) ? ctx.rng().Next32() : ctx.rng().Below(6);
    const std::uint8_t art = static_cast<std::uint8_t>(ctx.rng().Below(48));
    const std::uint16_t job = ctx.rng().Chance(1, 10) ? 0xab : 2;
    const std::uint32_t n = c.settler;
    const std::int32_t x = c.x, y = c.y;
    // Sometimes the settler is walled in (no step in three FindPath rounds)
    // or inside a ring with a gap (PlanLine needs many rounds).
    const std::uint32_t shape = ctx.rng().Below(20);
    const std::int32_t ringRadius = ctx.rng().Range(2, 4);
    const std::int32_t gap = static_cast<std::int32_t>(ctx.rng().Below(6));
    worlds.Both([&](CGameData* w) {
        auto block = [&](std::int32_t bx, std::int32_t by) {
            Tile& t = w->tiles[bx][by];
            t.walk_region = 1;
            t.area = 1;
            t.wide_region = 1;
        };
        if (shape < 3) {
            for (std::int32_t k = 0; k < 6; ++k) {
                block(x + g_directionDx[k], y + g_directionDy[k]);
            }
        } else if (shape < 6) {
            // Surrounded by working settlers: no step, the fallback.
            for (std::int32_t k = 0; k < 6; ++k) {
                const auto other = static_cast<std::uint16_t>(1 + (n + 97 * (k + 1)) % 31998);
                w->tiles[x + g_directionDx[k]][y + g_directionDy[k]].settler = other;
                w->settlers[other].job = SettlerJob::ArriveAtWork;
            }
        } else if (shape < 10) {
            for (std::int32_t k = 0; k < 6; ++k) {
                for (std::int32_t j = 0; j < ringRadius; ++j) {
                    if (k != gap || j != ringRadius / 2) {
                        block(x + ringRadius * g_directionDx[k] + j * g_directionDx[(k + 2) % 6],
                              y + ringRadius * g_directionDy[k] + j * g_directionDy[(k + 2) % 6]);
                    }
                }
            }
        }
        Settler& s = w->settlers[n];
        s.x = static_cast<std::uint16_t>(x);
        s.y = static_cast<std::uint16_t>(y);
        s.target_x = static_cast<std::uint16_t>(tx);
        s.target_y = static_cast<std::uint16_t>(ty);
        s.waypoint_x = static_cast<std::uint16_t>(wx);
        s.waypoint_y = static_cast<std::uint16_t>(wy);
        s.path_mode = mode;
        s.path_steps = steps;
        s.path_direction = direction;
        s.direction = facing;
        s.art = art;
        s.job = static_cast<SettlerJob>(job);
        Tile& here = w->tiles[x][y];
        here.walk_region = 0;
        here.area = 0;
        here.wide_region = 0;
        here.settler = static_cast<std::uint16_t>(n);
        if (freeTarget) {
            Tile& target = w->tiles[tx][ty];
            target.walk_region = 0;
            target.area = 0;
            target.wide_region = 0;
        }
    });
    return c;
}

// FindPath's set-up of the state and PlanLine's line towards the settler's
// target, computed with our functions (the same in both worlds).
PathState BuildLineState(CGameData* world, std::uint32_t number, std::uint8_t targetFree) {
    Settler& settler = world->settlers[number];
    PathState s;
    std::memset(&s, 0, sizeof(s));
    s.settler = static_cast<std::int32_t>(number);
    s.x = settler.x;
    s.y = settler.y;
    const Tile& here = world->tiles[s.x][s.y];
    s.walk_region = here.walk_region;
    s.area = here.area;
    s.wide_region = here.wide_region;
    s.sector_type = CGameData_SettlerGroup(world, nullptr, number);
    s.turn = settler.direction < 6 ? static_cast<std::int32_t>(settler.direction) : 1000;
    s.art_cost = g_settlerTypeTurnCost[settler.art];
    s.target_x = settler.target_x;
    s.target_y = settler.target_y;
    s.target_free = targetFree;
    s.dx = static_cast<std::int32_t>(settler.x) - s.target_x;
    s.dy = static_cast<std::int32_t>(settler.y) - s.target_y;
    s.abs_dx = Abs(s.dx);
    s.abs_dy = Abs(s.dy);
    s.trace_x = (s.target_x << 16) + 0x8000;
    s.trace_y = (s.target_y << 16) + 0x8000;
    const std::int32_t direction = Pathing_DirectionOfDelta(world, nullptr, s.dx, s.dy);
    s.sextant = direction;
    const std::int32_t* split = g_pathSplitTable[direction];
    s.along_a = split[1] * s.dy + split[0] * s.dx;
    s.along_b = split[3] * s.dy + split[2] * s.dx;
    const std::int32_t* axes = g_pathAxisTable[direction];
    s.axis_a_x = axes[0];
    s.axis_b_x = axes[1];
    s.axis_a_y = axes[2];
    s.axis_b_y = axes[3];
    Pathing_SetupLineStep(world, nullptr, &s);
    return s;
}

struct RouteFns {
    StateFn traceLine;
    SettlerStateFn followRightWall;
    SettlerStateFn planLine;
    FindPathFn findPath;
};

void CompareRouteFns(test::Context& ctx, const RouteFns& fns, int cases) {
    test::WorldPair worlds(ctx, kFullWorld);
    worlds.Both([](CGameData* w) {
        w->map_size = 768;
        for (std::int32_t i = 1; i < 768; ++i) {
            w->reciprocal[i] = 0x10000 / i;
        }
    });
    SanitizeWorld(ctx, worlds);
    const std::size_t settlersOffset = offsetof(CGameData, settlers);
    DebugLogRecorder log;
    for (int i = 0; i < cases; ++i) {
        const PathCase c = PreparePathCase(ctx, worlds);
        const std::uint32_t n = c.settler;
        const int which = static_cast<int>(ctx.rng().Below(4));
        const auto targetFree = static_cast<std::uint8_t>(ctx.rng().Below(2));
        // TraceLine first (ours, on both) for FollowRightWall, which only
        // runs after a blocked trace.
        PathState start = BuildLineState(worlds.ours(), n, targetFree);
        if (which == 1) {
            if (Pathing_TraceLine(worlds.ours(), nullptr, &start) != 0x20) {
                continue;
            }
        }
        std::vector<DebugLogCall> logA, logB;
        const bool ok = RunPathCase(
            ctx, worlds, start,
            [&](bool original, CGameData* w, PathState* state) -> std::int32_t {
                Settler* settler = &w->settlers[n];
                log.Take();
                std::uint32_t r = 0;
                switch (which) {
                    case 0:
                        r = (original ? Original_Pathing_TraceLine : fns.traceLine)(w, nullptr, state);
                        break;
                    case 1:
                        r = (original ? Original_Pathing_FollowRightWall : fns.followRightWall)(w, nullptr, settler,
                                                                                               state);
                        break;
                    case 2:
                        r = (original ? Original_Pathing_PlanLine : fns.planLine)(w, nullptr, settler, state);
                        break;
                    default:
                        r = (original ? Original_Pathing_FindPath : fns.findPath)(w, nullptr, n);
                        break;
                }
                (original ? logA : logB) = log.Take();
                return static_cast<std::int32_t>(r);
            },
            i, 500);
        bool same = ok && S3RE_EXPECT(logA == logB);
        for (std::int32_t dx = -kWindow; dx <= kWindow && same; dx += 1) {
            for (std::int32_t dy = -kWindow; dy <= kWindow && same; dy += 1) {
                const std::uint16_t other = worlds.original()->tiles[c.x + dx][c.y + dy].settler;
                if (other != 0) {
                    same = worlds.SameField(ctx, [&](CGameData* w) -> auto& { return w->settlers[other]; });
                }
            }
        }
        same = same && worlds.SameField(ctx, [&](CGameData* w) -> auto& { return w->settlers[n]; }) &&
               worlds.SameField(ctx, [](CGameData* w) -> auto& { return w->random_state; });
        if (!same || (i % 64 == 63 && !worlds.Same(ctx, settlersOffset, 32000 * sizeof(Settler)))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, function %d, settler %u at (%d, %d)", i, which, n, c.x, c.y);
            return;
        }
    }
    S3RE_EXPECT(worlds.Checkpoint(ctx));
}

const RouteFns kOurRouteFns = {&Pathing_TraceLine, &Pathing_FollowRightWall, &Pathing_PlanLine, &Pathing_FindPath};

// Wrong: the left-wall walker keeps the best angle of a wrong comparison.
std::uint32_t __fastcall WrongFollowRightWall(CGameData* world, void*, Settler* settler, PathState* state) {
    const std::uint32_t result = Pathing_FollowRightWall(world, nullptr, settler, state);
    if (result == 0x40) {  // noqa-style: a result flag
        state->target_x += 1;
    }
    return result;
}

// Wrong: the retry counter in the path mode's top bits is not decreased.
std::uint32_t __fastcall WrongPlanLine(CGameData* world, void*, Settler* settler, PathState* state) {
    const std::uint8_t retries = settler->path_mode & 0xc0;
    const std::uint32_t result = Pathing_PlanLine(world, nullptr, settler, state);
    settler->path_mode = static_cast<std::uint8_t>((settler->path_mode & 0x3f) | retries);
    return result;
}

// Wrong: a settler on the tile does not block when needEmpty is set.
std::int32_t __fastcall WrongTileCost(CGameData* world, void*, PathState* state, std::int32_t x, std::int32_t y,
                                      std::uint32_t, std::uint32_t withCost, std::uint32_t blockBusy) {
    return Pathing_TileCost(world, nullptr, state, x, y, 0, withCost, blockBusy);
}

// Wrong: the boundary between sextants 0 and 1 on the diagonal.
std::int32_t __fastcall WrongDirectionOfDelta(CGameData* world, void*, std::int32_t dx, std::int32_t dy) {
    if (dx > 0 && dx == dy) {
        return 0;
    }
    return Pathing_DirectionOfDelta(world, nullptr, dx, dy);
}

// Wrong: the turn of sextant 4 is not advanced.
std::uint32_t __fastcall WrongChooseSextant(CGameData* world, void*, PathState* state) {
    const std::int32_t turn = state->turn;
    const std::uint32_t result = Pathing_ChooseSextant(world, nullptr, state);
    if ((result & 0x1f) == 4) {
        state->turn = turn;
    }
    return result;
}

}  // namespace

S3RE_TEST(Pathing_TileCosts_MatchOriginal) {
    CompareTileCosts(ctx, &Pathing_TileCost, &Pathing_SectorTileCost, &Pathing_FreeTileCost, 60000);
}
S3RE_TEST(Pathing_TileCosts_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareTileCosts(probe, &WrongTileCost, &Pathing_SectorTileCost, &Pathing_FreeTileCost, 20000);
    S3RE_EXPECT(probe.failures() > 0);
}
S3RE_TEST(Pathing_Directions_MatchOriginal) {
    CompareDeltaFns(ctx, &Pathing_DirectionOfDelta, &Pathing_DirectionOfStep, &Pathing_Angle, 200000);
}
S3RE_TEST(Pathing_Directions_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareDeltaFns(probe, &WrongDirectionOfDelta, &Pathing_DirectionOfStep, &Pathing_Angle, 200000);
    S3RE_EXPECT(probe.failures() > 0);
}
S3RE_TEST(Pathing_StateFunctions_MatchOriginal) {
    CompareStateFns(ctx, &Pathing_DistanceAlong, &Pathing_TrackAngle, &Pathing_ChooseSextant, test::AnyFunction(&Pathing_SetupLineStep),
                    200000);
}
S3RE_TEST(Pathing_StateFunctions_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareStateFns(probe, &Pathing_DistanceAlong, &Pathing_TrackAngle, &WrongChooseSextant, test::AnyFunction(&Pathing_SetupLineStep),
                    20000);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(Pathing_WalkFunctions_MatchOriginal) {
    CompareWalkFns(ctx, kOurWalkFns, 40000);
}
S3RE_TEST(Pathing_WalkFunctions_ComparisonDetectsWrongImplementation) {
    WalkFns wrongEdge = kOurWalkFns;
    wrongEdge.followEdge = &WrongFollowEdge;
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareWalkFns(probe, wrongEdge, 4000);
    S3RE_EXPECT(probe.failures() > 0);
    WalkFns wrongBlocker = kOurWalkFns;
    wrongBlocker.resolveBlocker = &WrongResolveBlocker;
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    CompareWalkFns(probe2, wrongBlocker, 4000);
    S3RE_EXPECT(probe2.failures() > 0);
}

S3RE_TEST(Pathing_Routes_MatchOriginal) {
    CompareRouteFns(ctx, kOurRouteFns, 6000);
}
S3RE_TEST(Pathing_Routes_ComparisonDetectsWrongImplementation) {
    RouteFns wrongWall = kOurRouteFns;
    wrongWall.followRightWall = &WrongFollowRightWall;
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareRouteFns(probe, wrongWall, 1500);
    S3RE_EXPECT(probe.failures() > 0);
    RouteFns wrongPlan = kOurRouteFns;
    wrongPlan.planLine = &WrongPlanLine;
    test::Context probe2(ctx.name(), 2, /*quiet=*/true);
    CompareRouteFns(probe2, wrongPlan, 1500);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game

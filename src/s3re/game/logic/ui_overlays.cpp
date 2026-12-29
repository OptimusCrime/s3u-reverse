// Map overlays drawn by the logic thread: marks on tiles that the drawing
// code shows (for example the working area of a selected building). They
// take the logic thread in ECX and reach the world through this+0x3a0. A
// mark is the current search generation in tile byte +0xb (so a new
// generation clears all marks at once, see CGameData::NextSearchGeneration)
// plus a value in tile byte +0xc.
//
// CLogicThread::DrawOverlayLine (0x00523560): (x0, y0, x1, y1, value):
//   marks both end tiles (no map check), then n = TileDistance(x0, y0, x1,
//   y1); for k = 1..n (only if n is 1 or more as a signed int32) the tile
//   (x0 + k*(x1-x0)/n, y0 + k*(y1-y0)/n) (signed division, rounding to
//   zero; 32-bit sums) if it is on the map (signed compares with the map
//   size). Value is stored as a byte. EAX (one caller tail-returns it) =
//   n if n <= 0 as an int32, else 0. ret 0x14.
// CLogicThread::DrawWorkAreaOverlay (0x00523840): (building): starts a new
//   search generation, then marks four rings around the building: the
//   building type (byte +0x6) gives an offset table entry N (type 2 and 3:
//   3000, 5 and 0x33: 1500, 0x18: 300, 0x1e: 800, 0xe: 150, 0x24: 400,
//   0x19: 2000; other types draw nothing); r = the table's dword +0x8 of
//   entry N, minus 1 (the offset table at world+0x110a588 has 16-byte
//   entries: int32 dx, int32 dy, dword +0x8 nondecreasing, probably a
//   distance). The centre is the word pair +0x30/+0x32 when byte +0x21
//   (buildup) is 0, else +0xe/+0x14. Going through the entries while their
//   +0x8 value is at most r: an entry whose value equals the current
//   threshold (r/4, then 2r/4, 3r/4, 4r/4: each time an entry's value is
//   above it, the threshold moves on, the ring number k = 1..4 goes up and
//   that entry is skipped) marks centre + (dx, dy) with value k, if that
//   tile is on the map (unsigned compares) and in the same area (tile word
//   +0x14) as the building's tile (+0xa/+0xc). EAX (one caller
//   tail-returns it) = the world pointer. ret 4.
// CLogicThread::DrawBuildingRouteOverlay (0x005236b0): (building): starts a
//   new search generation and draws up to four DrawOverlayLine segments
//   (values 1..4) through the points of the building's extra record (uint16
//   +0x34 = record number; 0x5a-byte records at world+0x10f45e8, see
//   CGameData::AllocBuildingExtra): points 1..3 x at +0x2/+0x4/+0x6, y at
//   +0xa/+0xc/+0xe, 0xffff = not set (skipped); the end point x +0x8, y
//   +0x10 (nothing is drawn if its x is 0xffff). The line starts at the
//   building's word pair +0x2/+0x4 for type (+0x6) 0x22, +0x30/+0x32 for
//   type 0x21, and otherwise (an original quirk, probably never reached) at
//   (building, building). Probably a trade route (types 0x21/0x22 would be
//   the trading buildings). Callers (ProcessEvents, ExecuteCommands)
//   tail-return EAX, but theirs is ignored or overwritten: not reproduced.
//   ret 4.

#include "game/enums/buildings.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "game/logic/logic_thread_layout.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using layout::Tile;

constexpr std::uint16_t kNoPoint = 0xffff;

CGameData* WorldOf(CLogicThread* self) {
    return self->world;
}

// Tile (x, y), addressed in 32 bits like the original (any x and y).
Tile& OverlayTile(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

void MarkOverlayTile(CGameData* world, Tile& tile, std::uint32_t value) {
    tile.search_mark = world->search_generation;
    tile.overlay_value = static_cast<std::uint8_t>(value);
}

// The offset table entry whose distance gives the working area of a building type; 0 = none.
std::uint32_t WorkAreaEntry(std::uint32_t type) {
    switch (type) {
    case Value(BuildingType::Woodcutter): return 3000;
    case Value(BuildingType::Stonecutter): return 3000;
    case Value(BuildingType::Forester): return 1500;
    case Value(BuildingType::Vineyard): return 150;
    case Value(BuildingType::Farm): return 300;
    case Value(BuildingType::Fishery): return 2000;
    case Value(BuildingType::Waterworks): return 800;
    case Value(BuildingType::RiceFarm): return 400;
    case Value(BuildingType::Apiary): return 1500;
    default: return 0;
    }
}

}  // namespace

using LineFn = std::uint32_t(__fastcall*)(CLogicThread* self, void* edx, std::uint32_t x0, std::uint32_t y0,
                                          std::uint32_t x1, std::uint32_t y1, std::uint32_t value);
using WorkAreaFn = std::uint32_t(__fastcall*)(CLogicThread* self, void* edx, std::uint32_t building);

// Purpose: Display only: marks the tiles along a straight line on the map (for an overlay the drawing code
// shows, e.g. probably a connection between two places).
void __fastcall CLogicThread_DrawOverlayLine(CLogicThread* self, void*, std::uint32_t x0, std::uint32_t y0,
                                                      std::uint32_t x1, std::uint32_t y1, std::uint32_t value) {
    CGameData* world = WorldOf(self);
    MarkOverlayTile(world, OverlayTile(world, x0, y0), value);
    MarkOverlayTile(world, OverlayTile(world, x1, y1), value);
    const std::uint32_t steps = TileDistance(x0, y0, x1, y1);
    if (static_cast<std::int32_t>(steps) < 1) {
        return;
    }
    const std::uint32_t dx = x1 - x0;
    const std::uint32_t dy = y1 - y0;
    std::uint32_t sumX = dx;
    std::uint32_t sumY = dy;
    const auto n = static_cast<std::int32_t>(steps);
    for (std::uint32_t k = steps; k != 0; --k) {
        const auto x = static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int32_t>(sumX) / n) + x0);
        const auto y = static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int32_t>(sumY) / n) + y0);
        const auto size = static_cast<std::int32_t>(world->map_size);
        if (x >= 0 && x < size && y >= 0 && y < size) {
            MarkOverlayTile(world, OverlayTile(world, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y)),
                            value);
        }
        sumX += dx;
        sumY += dy;
    }
}

// Purpose: Display only: when a building is selected, marks four rings around it showing how far its
// workers go (e.g. woodcutter, fisher, hunter); only tiles in the building's own area are marked.
void __fastcall CLogicThread_DrawWorkAreaOverlay(CLogicThread* self, void*, std::uint32_t building) {
    CGameData* world = WorldOf(self);
    CGameData_NextSearchGeneration(world, nullptr);
    const layout::Building& record = world->buildings[building];
    const std::uint32_t entry = WorkAreaEntry(Value(record.art));
    if (entry == 0) {
        return;
    }
    // The offset table's distances and offsets, compared and added as
    // unsigned 32-bit values like the original.
    auto value = [&](std::uint32_t i) { return static_cast<std::uint32_t>(world->offsets[i].distance); };
    const std::uint32_t radius = value(entry) - 1;
    std::uint32_t cx = 0;
    std::uint32_t cy = 0;
    if (record.buildup == 0) {
        cx = record.work_x;
        cy = record.work_y;
    } else {
        // Words +0xe and +0x14 (checked in the assembly: [edi+eax+01499E72h]
        // and [...+01499E78h]); their names in layout.h describe other uses.
        cx = record.pile_ring;
        cy = record.piles[2];
    }
    std::uint32_t sum = radius;
    std::uint32_t threshold = radius >> 2;
    std::uint32_t ring = 1;
    for (std::uint32_t i = 0; value(i) <= radius; ++i) {
        const std::uint32_t v = value(i);
        if (v < threshold) {
            continue;
        }
        if (v > threshold) {
            sum += radius;
            ++ring;
            threshold = sum >> 2;
            continue;
        }
        const std::uint32_t x = cx + static_cast<std::uint32_t>(world->offsets[i].dx);
        const std::uint32_t y = cy + static_cast<std::uint32_t>(world->offsets[i].dy);
        const std::uint32_t size = world->map_size;
        if (x >= size || y >= size) {
            continue;
        }
        const Tile& home = OverlayTile(world, record.door_x, record.door_y);
        if (OverlayTile(world, x, y).area == home.area) {
            MarkOverlayTile(world, OverlayTile(world, x, y), ring);
        }
    }
}

// Purpose: Display only: when a trading building (probably market or port) is selected, draws its route
// as lines on the map: from the building through up to three waypoints to the destination.
void __fastcall CLogicThread_DrawBuildingRouteOverlay(CLogicThread* self, void*, std::uint32_t building) {
    CGameData* world = WorldOf(self);
    const layout::Building& record = world->buildings[building];
    const std::uint8_t type = Value(record.art);
    std::uint32_t x = building;
    std::uint32_t y = building;
    if (type == Value(BuildingType::Marketplace)) {
        x = record.x;
        y = record.y;
    } else if (type == Value(BuildingType::Harbour)) {
        x = record.work_x;
        y = record.work_y;
    }
    const layout::Trade& extra = world->trades[record.trade];
    CGameData_NextSearchGeneration(world, nullptr);
    if (extra.route_x[3] == kNoPoint) {
        return;
    }
    for (std::uint32_t point = 0; point < 3; ++point) {
        const std::uint16_t px = extra.route_x[point];
        if (px == kNoPoint) {
            continue;
        }
        const std::uint32_t py = extra.route_y[point];
        CLogicThread_DrawOverlayLine(self, nullptr, x, y, px, py, point + 1);
        x = px;
        y = py;
    }
    CLogicThread_DrawOverlayLine(self, nullptr, x, y, extra.route_x[3], extra.route_y[3], 4);
}

S3RE_HOOK(0x00523560, CLogicThread_DrawOverlayLine, decltype(&CLogicThread_DrawOverlayLine), Original_CLogicThread_DrawOverlayLine,
          CLogicThread_DrawOverlayLine);
S3RE_HOOK(0x00523840, CLogicThread_DrawWorkAreaOverlay, decltype(&CLogicThread_DrawWorkAreaOverlay), Original_CLogicThread_DrawWorkAreaOverlay,
          CLogicThread_DrawWorkAreaOverlay);
using RouteFn = decltype(&CLogicThread_DrawBuildingRouteOverlay);
S3RE_HOOK(0x005236b0, CLogicThread_DrawBuildingRouteOverlay, RouteFn, Original_CLogicThread_DrawBuildingRouteOverlay,
          CLogicThread_DrawBuildingRouteOverlay);

}  // namespace s3re::game

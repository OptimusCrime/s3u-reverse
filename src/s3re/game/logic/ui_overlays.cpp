// Map overlays: marks on tiles that the drawing code shows (for example the working area of a selected building). A
// mark is the current search generation in the tile's search byte (so a new generation clears all marks at once, see
// CGameData::NextSearchGeneration) plus a value in the overlay byte.

#include "game/enums/buildings.h"
#include "game/layout.h"
#include "game/replacements.h"
#include "game/logic/logic_thread_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using layout::Tile;

constexpr std::uint16_t kNoPoint = 0xffff;

CGameData* WorldOf(CLogicThread* self) { return self->world.get(); }

// Tile (x, y), any x and y.
Tile& OverlayTile(CGameData* world, int x, int y) { return TileAtOffset(world, TileOffset(x, y)); }

void MarkOverlayTile(CGameData* world, Tile& tile, int value) {
    tile.search_mark = world->search_generation;
    tile.overlay_value = static_cast<std::uint8_t>(value);
}

// The offset table entry whose distance gives the working area of a building type; 0 = none.
int WorkAreaEntry(int type) {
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

// Display only: marks the tiles along a straight line on the map with `value`.
void CLogicThread::DrawOverlayLine(int x0, int y0, int x1, int y1, int value) {
    CGameData* world = WorldOf(this);
    MarkOverlayTile(world, OverlayTile(world, x0, y0), value);
    MarkOverlayTile(world, OverlayTile(world, x1, y1), value);
    const int steps = TileDistance(x0, y0, x1, y1);
    if (steps < 1) {
        return;
    }
    const int dx = x1 - x0;
    const int dy = y1 - y0;
    int sumX = dx;
    int sumY = dy;
    for (int k = steps; k != 0; --k) {
        const int x = (sumX / steps) + x0;
        const int y = (sumY / steps) + y0;
        const auto size = static_cast<int>(world->map_size);
        if (x >= 0 && x < size && y >= 0 && y < size) {
            MarkOverlayTile(world, OverlayTile(world, x, y), value);
        }
        sumX += dx;
        sumY += dy;
    }
}

// Display only: when a building is selected, marks four rings around it showing how far its workers go (e.g.
// woodcutter, fisher, hunter), at 1/4, 2/4, 3/4 and 4/4 of that distance; only tiles in the building's own area are
// marked.
void CLogicThread::DrawWorkAreaOverlay(int building) {
    CGameData* world = WorldOf(this);
    world->NextSearchGeneration();
    const layout::Building& record = world->buildings[building];
    const int entry = WorkAreaEntry(Value(record.art));
    if (entry == 0) {
        return;
    }
    // The offset table's distances and offsets, compared and added as unsigned 32-bit values.
    auto value = [&](int i) { return world->offsets[i].distance; };
    const int radius = value(entry) - 1;
    int cx = 0;
    int cy = 0;
    if (record.buildup == 0) {
        cx = record.work_x;
        cy = record.work_y;
    } else {
        // (A site's work area is kept in these two fields, whose names describe other uses.)
        cx = record.pile_ring;
        cy = record.piles[2];
    }
    int sum = radius;
    int threshold = radius >> 2;
    int ring = 1;
    for (int i = 0; value(i) <= radius; ++i) {
        const int v = value(i);
        if (v < threshold) {
            continue;
        }
        if (v > threshold) {
            sum += radius;
            ++ring;
            threshold = sum >> 2;
            continue;
        }
        const int x = cx + world->offsets[i].dx;
        const int y = cy + world->offsets[i].dy;
        if (!world->IsOnMap(x, y)) {
            continue;
        }
        const Tile& home = OverlayTile(world, record.door_x, record.door_y);
        if (OverlayTile(world, x, y).area == home.area) {
            MarkOverlayTile(world, OverlayTile(world, x, y), ring);
        }
    }
}

// Display only: when a harbour or marketplace is selected, draws its route as lines on the map (values 1..4): from the
// building through up to three waypoints to the destination. Nothing without a destination. Quirk kept: a building of
// another type (probably never) starts at (building, building).
void CLogicThread::DrawBuildingRouteOverlay(int building) {
    CGameData* world = WorldOf(this);
    const layout::Building& record = world->buildings[building];
    const std::uint8_t type = Value(record.art);
    int x = building;
    int y = building;
    if (type == Value(BuildingType::Marketplace)) {
        x = record.x;
        y = record.y;
    } else if (type == Value(BuildingType::Harbour)) {
        x = record.work_x;
        y = record.work_y;
    }
    const layout::Trade& extra = world->trades[record.trade];
    world->NextSearchGeneration();
    if (extra.route_x[3] == kNoPoint) {
        return;
    }
    for (int point = 0; point < 3; ++point) {
        const std::uint16_t px = extra.route_x[point];
        if (px == kNoPoint) {
            continue;
        }
        const int py = extra.route_y[point];
        DrawOverlayLine(x, y, px, py, point + 1);
        x = px;
        y = py;
    }
    DrawOverlayLine(x, y, extra.route_x[3], extra.route_y[3], 4);
}

S3RE_METHOD(0x00523560, CLogicThread::DrawOverlayLine);
S3RE_METHOD(0x00523840, CLogicThread::DrawWorkAreaOverlay);
S3RE_METHOD(0x005236b0, CLogicThread::DrawBuildingRouteOverlay);

}  // namespace s3re::game

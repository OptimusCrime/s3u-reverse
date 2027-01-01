// UpdateSettlers: geologists, pioneers, field and drink workers (settler_jobs.h).
//
// - The geologist (GeologistWork 0xd4 / 0xd5): marks the resource of the tile it stands on with a sign object and tells the
//   local player about finds.
// - The pioneer (PioneerWork 0x12e / 0x12f): takes the tile it stands on and encloses foreign land that its new border
//   closes off (a wall walk around the blocked neighbour region, then a flood fill on tile_ring2).
// - The rice farmer (0xe2..0xf2) and the winegrower (0xf3..0x104): look for a field to harvest or a spot to plant around
//   their building's work point (the offset table), walk there, plant (MakeFieldTile) or harvest and bring the goods home.
// - Three two-input workshops (0x105..0x122): the distiller (coal and rice -> rice liquor), the powder maker (coal and
//   sulfur -> gunpowder) and the brewer (water and grain -> beer), and the charcoal burner (0x11a..0x127: five boards ->
//   coal).
//
// Settler fields as used here: +0x15 slot (0 / 1 / 2: what the worker carries out or in), +0x17 a step counter of the
// harvest animation, +0x10 (next) the search cursor into the offset table while it looks for a field. Building +0x19
// (kind_bytes[0]) counts the workers that started.

#include "game/environment/map_effects.h"
#include "game/enums/objects.h"
#include "game/enums/resources.h"
#include "game/enums/terrain.h"
#include "game/settlers/jobs/settler_jobs.h"
#include "game/world.h"

namespace s3re::game::settler_jobs {

namespace {

using G = Good;

constexpr std::uint8_t kTileBlockedOrFootprint = 0x09;  // layout::kTileBlocked | kTileBuildingFootprint
constexpr std::uint8_t kTileNotFree = 0x4d;             // 0x12e: blocked, footprint, has building, owned
constexpr std::uint8_t kTileFlag02Clear = 0xfd;
constexpr std::uint8_t kFree = 0xff;
constexpr std::uint32_t kSearchTries = 50;  // offset-table entries tried per search step
constexpr std::uint32_t kRingSize = 10000;  // tile_ring2

// ------------------------------------------------------------------ helpers

Tile& DoorTile(CGameData* world, const Building& b) { return TileAt(world, b.door_x, b.door_y); }
// 0x4ece3b: the worker starts in its building (and its field search starts over).
JobResult StartWork(SettlerContext& ctx, Job first) {
    ctx.settler.next = 0;
    return StartAtWorkplace(ctx, first);
}

// 0x4f73bb: frees the tile and runs the new job at once.
JobResult ReleaseTileAndRepeat(SettlerContext& ctx) {
    ctx.OwnTile().settler = 0;
    ctx.settler.counter = 0;
    return JobResult::Again;
}

// Leaves the building towards a field (0xe4, 0xea, 0xf5, 0xfb).
JobResult LeaveBuilding(SettlerContext& ctx, std::uint8_t slot, Job walk) {
    ctx.world->MoveSettlerToBuildingTileB(ctx.number);
    ctx.settler.slot = slot;
    ctx.settler.counter = 0;
    ctx.settler.job = walk;
    return JobResult::Again;
}

// ------------------------------------------------------------------ geologist

struct GeologistSign {
    std::uint8_t first, last;  // resource byte range (Tile::resources)
    std::uint8_t sign;         // object placed
    std::uint8_t found;        // the sign pair reported (sign or sign - 1); 0 = not reported
    int raceA, raceB;          // reported only for these races (-1 = any)
};

// 0x4f335a: resource -> sign. Coal 0x11..0x1f, iron 0x21..0x2f,
// gold 0x31..0x3f, then two more kinds reported only for races 1 / 3 and 2 / 3.
constexpr GeologistSign kSigns[] = {
    {0x11, 0x17, 0xe9, 0xe9, -1, -1}, {0x18, 0x1f, 0xea, 0xe9, -1, -1}, {0x21, 0x27, 0xeb, 0xeb, -1, -1},
    {0x28, 0x2f, 0xec, 0xeb, -1, -1}, {0x31, 0x37, 0xed, 0xed, -1, -1}, {0x38, 0x3f, 0xee, 0xed, -1, -1},
    {0x41, 0x47, 0xef, 0xef, 1, 3},   {0x48, 0x4f, 0xf0, 0xef, 1, 3},   {0x51, 0x57, 0xf1, 0xf1, 2, 3},
    {0x58, 0x5f, 0xf2, 0xf1, 2, 3},
};

// Notification kinds per reported sign: [0] a deposit (five or more signs
// near), [1] a first sign of its kind (none near).
std::uint32_t SignNotification(std::uint32_t found, bool deposit) {
    switch (found) {
    case 0xe9: return deposit ? 0x24 : 0x1f;  // noqa-style: object ids and notification kinds
    case 0xeb: return deposit ? 0x25 : 0x20;  // noqa-style: object ids and notification kinds
    case 0xed: return deposit ? 0x26 : 0x21;  // noqa-style: object ids and notification kinds
    case 0xef: return deposit ? 0x27 : 0x22;  // noqa-style: object ids and notification kinds
    case 0xf1: return deposit ? 0x28 : 0x23;  // noqa-style: object ids and notification kinds
    default: return 0;
    }
}

// 0xd4: the geologist examines its tile.
JobResult GeologistWork(SettlerContext& ctx) {
    CGameData* const world = ctx.world;
    ctx.settler.job = Job::GeologistDone;
    ctx.Animate(0xd5);
    Tile& tile = ctx.OwnTile();
    const std::uint32_t resources = tile.resources;
    std::uint32_t found = 0;
    tile.object = kObjectSignNothing;
    for (const GeologistSign& s : kSigns) {
        if (resources < s.first || resources > s.last) {
            continue;
        }
        tile.object = s.sign;
        const std::int32_t race = Value(PlayerAt(world, ctx.settler.owner).race);
        if (s.raceA < 0 || race == s.raceA || race == s.raceB) {
            found = s.found;
        }
        break;
    }
    if (resources == 0) {
        return JobResult::Next;
    }
    // Count the signs of the same kind within distance 4 (offset table from entry 1).
    std::uint32_t count = 0;
    bool counted = false;
    if (world->offsets[1].distance <= 4) {
        counted = true;
        for (std::uint32_t k = 1;; ++k) {
            const std::uint32_t x = ctx.settler.x + static_cast<std::uint32_t>(world->offsets[k].dx);
            const std::uint32_t y = ctx.settler.y + static_cast<std::uint32_t>(world->offsets[k].dy);
            if (world->IsOnMap(x, y) != 0) {
                const std::uint32_t object = TileAt(world, x, y).object;
                if (object == found || object == found + 1) {
                    ++count;
                }
            }
            if (world->offsets[k + 1].distance > 4) {
                break;
            }
        }
    }
    if (counted && count >= 5) {
        const std::uint32_t kind = SignNotification(found, true);
        if (kind != 0) {
            world->NotifyLocalPlayer(ctx.settler.owner, kind, ctx.settler.x, ctx.settler.y);
        }
        return JobResult::Next;
    }
    if (counted && count != 0) {
        return JobResult::Next;
    }
    const std::uint32_t kind = SignNotification(found, false);
    if (kind != 0) {
        world->NotifyLocalPlayer(ctx.settler.owner, kind, ctx.settler.x, ctx.settler.y);
    }
    world->map_effects.SpawnGeologistSignSound(g_gameTick, EffectPlaceOf(world, ctx.settler.x, ctx.settler.y));
    return JobResult::Next;
}

// 0xd5 and 0x12f: back to idle.
JobResult BackToIdle(SettlerContext& ctx) {
    ctx.settler.job = Job::UnitIdle;
    ctx.settler.counter = 0;
    ctx.settler.direction = 0;
    ctx.settler.frame = 0;
    ctx.OwnTile().flags &= kTileFlag02Clear;
    return JobResult::Next;
}

// ------------------------------------------------------------------ pioneer

// A tile the pioneer's land grab can take: not of its team, blocked or a
// footprint, and a terrain class with a high nibble.
bool SameTeam(SettlerContext& ctx, std::uint8_t owner) {
    return owner != kFree && TeamOf(ctx.world, owner) == TeamOf(ctx.world, ctx.settler.owner);
}

// Takes tile (x, y) for the pioneer's player (0x4f3b02.., 0x4f3c25..).
void TakeTile(SettlerContext& ctx, std::uint32_t x, std::uint32_t y, std::uint8_t owner, std::uint8_t flags) {
    if (owner == ctx.settler.owner) {
        return;
    }
    if (owner != kFree) {
        if ((flags & layout::kTileBuildingFootprint) != 0) {
            ctx.world->DestroyBuildingAt(x, y);
        }
        ctx.world->ClearTileOwner(x, y);
    }
    ctx.world->SetOwnerOfFreeTile(x, y, ctx.settler.owner);
}

// 0x4f3ad4: flood fill from (x, y) over the takeable tiles.
void FillEnclosure(SettlerContext& ctx, std::uint32_t x, std::uint32_t y, Tile& start) {
    CGameData* const world = ctx.world;
    world->tile_ring2[0].x = static_cast<std::uint16_t>(x);
    world->tile_ring2[0].y = static_cast<std::uint16_t>(y);
    world->tile_ring2_index.read = 0;
    world->tile_ring2_index.write = 1;
    TakeTile(ctx, x, y, start.owner, start.flags);
    while (world->tile_ring2_index.read != world->tile_ring2_index.write) {
        const std::uint32_t read = world->tile_ring2_index.read;
        const std::uint32_t cx = world->tile_ring2[read].x;
        const std::uint32_t cy = world->tile_ring2[read].y;
        world->UpdateBorderFlagsAround(cx, cy);
        for (std::uint32_t d = 0; d <= 5; ++d) {
            const std::uint32_t ex = NeighbourX(cx, d);
            const std::uint32_t ey = NeighbourY(cy, d);
            if (ex >= world->map_size || ey >= world->map_size) {
                continue;
            }
            Tile& t = TileAt(world, ex, ey);
            const std::uint8_t owner = t.owner;
            if (SameTeam(ctx, owner)) {
                continue;
            }
            const std::uint8_t flags = t.flags;
            if ((flags & kTileBlockedOrFootprint) == 0 || (t.terrain & 0xf0) == 0) {
                continue;
            }
            TakeTile(ctx, ex, ey, owner, flags);
            const std::uint32_t write = world->tile_ring2_index.write;
            world->tile_ring2[write].x = static_cast<std::uint16_t>(ex);
            world->tile_ring2[world->tile_ring2_index.write].y = static_cast<std::uint16_t>(ey);
            if (++world->tile_ring2_index.write == kRingSize) {
                world->tile_ring2_index.write = 0;
            }
        }
        if (++world->tile_ring2_index.read == kRingSize) {
            world->tile_ring2_index.read = 0;
        }
    }
}

// 0x4f398a: walks along the edge of the takeable region that
// contains (nx, ny), starting towards the pioneer. True when the walk came
// back to the start three times or turned six times in a row (the region
// is enclosed); false when it met an edge it cannot pass.
bool RegionIsEnclosed(SettlerContext& ctx, std::uint32_t nx, std::uint32_t ny, std::uint32_t d) {
    CGameData* const world = ctx.world;
    std::uint32_t cx = nx;
    std::uint32_t cy = ny;
    std::uint32_t dir = (d + 3) % 6;
    std::uint32_t closed = 0;
    std::uint32_t turns = 0;
    while (closed != 3) {
        const std::uint32_t px = NeighbourX(cx, dir);
        const std::uint32_t py = NeighbourY(cy, dir);
        const Tile& t = TileAt(world, px, py);
        const bool sameTeam = SameTeam(ctx, t.owner);
        if (!sameTeam && (t.flags & kTileBlockedOrFootprint) != 0 && (t.terrain & 0xf0) != 0) {
            cx = px;
            cy = py;
            dir = NextDirection(dir);
            turns = 0;
            if (px == nx && py == ny) {
                ++closed;
            }
            continue;
        }
        if (!sameTeam && (t.terrain & 0xf0) != 0) {
            return false;  // 0x4f3ac9 (closed is never 3 here)
        }
        dir = PreviousDirection(dir);
        if (++turns == 6) {
            closed = 3;
        }
    }
    return true;
}

// 0x12e: the pioneer takes its tile and encloses cut-off land.
JobResult PioneerWork(SettlerContext& ctx) {
    CGameData* const world = ctx.world;
    ctx.settler.job = Job::PioneerDone;
    ctx.Animate(0x110);
    const std::uint32_t x = ctx.settler.x;
    const std::uint32_t y = ctx.settler.y;
    Tile& here = TileAt(world, x, y);
    if ((here.flags & kTileNotFree) != 0) {
        return JobResult::Next;
    }
    const std::uint8_t owner = here.owner;
    if (owner != kFree) {
        if (owner == ctx.settler.owner) {
            return JobResult::Next;
        }
        const std::uint32_t kind = TeamOf(world, ctx.settler.owner) == TeamOf(world, owner) ? 6 : 5;
        world->NotifyLocalPlayer(owner, kind, x, y);
        world->ClearTileOwner(ctx.settler.x, ctx.settler.y);
    }
    world->SetOwnerOfFreeTile(ctx.settler.x, ctx.settler.y, ctx.settler.owner);
    world->UpdateBorderFlagsAround(ctx.settler.x, ctx.settler.y);
    for (std::uint32_t d = 0; d <= 5; ++d) {
        const std::uint32_t nx = NeighbourX(ctx.settler.x, d);
        const std::uint32_t ny = NeighbourY(ctx.settler.y, d);
        Tile& next = TileAt(world, nx, ny);
        if (SameTeam(ctx, next.owner)) {
            continue;
        }
        if ((next.flags & kTileBlockedOrFootprint) == 0 || (next.terrain & 0xf0) == 0) {
            continue;
        }
        if (RegionIsEnclosed(ctx, nx, ny, d)) {
            FillEnclosure(ctx, nx, ny, next);
        }
    }
    return JobResult::Next;
}

// ------------------------------------------------------------------ fields

// The search of the rice farmer and the winegrower: up to 50 offset-table entries from the settler's cursor (+0x10)
// around the building's work point. 2 = a ripe field, 1 = a spot to plant.
struct FieldSearch {
    std::uint32_t margin;  // positions closer than this to the map edge are skipped
    std::uint8_t ripeFirst, ripeLast;
    std::uint16_t cursorEnd;  // the cursor wraps to 0 here
    std::uint16_t counter;    // counter when something was found
    Job harvest, plant;       // next jobs
    std::uint32_t harvestAnimation, plantAnimation;
    bool (*canPlant)(SettlerContext& ctx, std::uint32_t x, std::uint32_t y, std::uint32_t offset);
};

// A free, unblocked tile of the building's area.
bool IsFreeFieldTile(CGameData* world, const Building& b, std::uint32_t offset) {
    const Tile& t = TileAtOffset(world, offset);
    return t.area == DoorTile(world, b).area && t.object == 0 && t.object_number == 0 &&
           (t.flags & kTileBlockedOrFootprint) == 0;
}

bool CanPlantRice(SettlerContext& ctx, std::uint32_t, std::uint32_t, std::uint32_t offset) {
    return IsFreeFieldTile(ctx.world, ctx.Workplace(), offset) &&
           TileAtOffset(ctx.world, offset).terrain == kTerrainSwampyGrass;
}

bool IsVineTerrain(std::uint8_t terrain) {
    return terrain == kTerrainGrass || terrain == kTerrainGrass24 || terrain == kTerrainField;
}

// 0x4f466b / 0x4f4aee: one of three rows of vine
// plots around the tile is free of objects and buildings / piles.
bool VineRowFree(CGameData* world, std::uint32_t offset) {
    auto empty = [&](std::int32_t dx, std::int32_t dy) {
        const Tile& t = TileNear(world, offset, dx, dy);
        return t.object == 0 && t.object_number == 0;
    };
    const bool rowA = empty(-1, 0) && empty(1, 0) && empty(-1, -1) && empty(1, 1) && empty(-1, 1) && empty(-1, -2) &&
                      empty(1, -1) && empty(1, 2);
    const bool rowB = empty(-1, 0) && empty(1, 0) && empty(0, -1) && empty(0, 1) && empty(-2, -1) && empty(-1, -2) &&
                      empty(1, 2) && empty(2, 1);
    const bool rowC = empty(0, -1) && empty(0, 1) && empty(-1, -1) && empty(1, 1) && empty(-2, -1) && empty(1, -1) &&
                      empty(-1, 1) && empty(2, 1);
    return rowA || rowB || rowC;
}

// The checks before a vine is planted (0x4f460f.., 0x4f4a92..); TileSlope is
// only called for a free tile of vine terrain.
bool CanPlantVineAt(SettlerContext& ctx, std::uint32_t x, std::uint32_t y, std::uint32_t offset) {
    if (!IsFreeFieldTile(ctx.world, ctx.Workplace(), offset) ||
        !IsVineTerrain(TileAtOffset(ctx.world, offset).terrain)) {
        return false;
    }
    if (ctx.world->TileSlope(x, y) < 7) {
        return false;
    }
    return VineRowFree(ctx.world, offset);
}

JobResult SearchField(SettlerContext& ctx, const FieldSearch& s) {
    CGameData* const world = ctx.world;
    Building& b = ctx.Workplace();
    if ((b.request_flags & kRequestWork) == 0) {
        ctx.settler.counter = kWaitTicks;
        return JobResult::Next;
    }
    std::uint32_t found = 0;
    std::uint32_t tries = 0;
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    while (found == 0 && tries < kSearchTries) {
        const layout::MapOffset& o = world->offsets[ctx.settler.next + tries];
        x = b.work_x + static_cast<std::uint32_t>(o.dx);
        y = b.work_y + static_cast<std::uint32_t>(o.dy);
        const std::uint32_t limit = world->map_size - s.margin;
        if (x < s.margin || x >= limit || y < s.margin || y >= limit) {
            ++tries;
            continue;
        }
        const std::uint32_t offset = TileOffset(x, y);
        if (PileAt(world, b.pile_ring).amount <= kPileFull) {
            const std::uint8_t object = TileAtOffset(world, offset).object;
            if (object >= s.ripeFirst && object <= s.ripeLast &&
                TileAtOffset(world, offset).area == DoorTile(world, b).area) {
                found = 2;
                break;
            }
        }
        if (s.canPlant(ctx, x, y, offset)) {
            found = 1;
        } else {
            ++tries;
        }
    }
    ctx.settler.next = static_cast<std::uint16_t>(ctx.settler.next + tries);
    if (tries == 0) {
        ctx.settler.next = static_cast<std::uint16_t>(ctx.settler.next + 1);
    }
    if (ctx.settler.next >= s.cursorEnd) {
        ctx.settler.next = 0;
    }
    if (found == 0) {
        return WaitTen(ctx);
    }
    ctx.settler.counter = s.counter;
    ctx.settler.next = 0;
    if (!world->CanSettlerEnterTile(x, y, ctx.settler.owner, Value(ctx.settler.art))) {
        return JobResult::Next;
    }
    ctx.OwnTile().settler = static_cast<std::uint16_t>(ctx.number);
    ctx.SetTarget(x, y);
    ctx.settler.job = found == 2 ? s.harvest : s.plant;
    ctx.Animate(found == 2 ? s.harvestAnimation : s.plantAnimation);
    return JobResult::Next;
}

constexpr FieldSearch kRiceSearchParams{1,
                                        kObjectRiceRipeFirst,
                                        kObjectRiceRipeLast,
                                        400,
                                        1,
                                        Job::RiceFarmerLeaveToHarvest,
                                        Job::RiceFarmerLeaveToPlant,
                                        0xe4,
                                        0xdf,
                                        &CanPlantRice};
constexpr FieldSearch kVineSearchParams{2,
                                        kObjectVineRipeFirst,
                                        kObjectVineRipeLast,
                                        150,
                                        0,
                                        Job::WinegrowerLeaveToHarvest,
                                        Job::WinegrowerLeaveToPlant,
                                        0xed,
                                        0xe8,
                                        &CanPlantVineAt};

// 0xe6: plants rice on the settler's tile (a patch of seven tiles).
JobResult PlantRice(SettlerContext& ctx) {
    CGameData* const world = ctx.world;
    const std::uint32_t x = ctx.settler.x;
    const std::uint32_t y = ctx.settler.y;
    const std::uint32_t offset = TileOffset(x, y);
    if (!IsFreeFieldTile(world, ctx.Workplace(), offset) ||
        TileAtOffset(world, offset).terrain != kTerrainSwampyGrass) {
        ctx.settler.job = Job::RiceFarmerWalkHome;
        return WalkToDoor(ctx);
    }
    world->MakeFieldTile(x, y);
    // The six neighbours, each with the settler's position read again.
    world->MakeFieldTile(ctx.settler.x + 1u, ctx.settler.y);
    world->MakeFieldTile(ctx.settler.x - 1u, ctx.settler.y);
    world->MakeFieldTile(ctx.settler.x, ctx.settler.y + 1u);
    world->MakeFieldTile(ctx.settler.x, ctx.settler.y - 1u);
    world->MakeFieldTile(ctx.settler.x + 1u, ctx.settler.y + 1u);
    world->MakeFieldTile(ctx.settler.x - 1u, ctx.settler.y - 1u);
    ctx.settler.job = Job::RiceFarmerPlanted;
    ctx.Animate(0xe0);
    return JobResult::Next;
}

// 0xf7: plants a vine on the settler's tile.
JobResult PlantVine(SettlerContext& ctx) {
    CGameData* const world = ctx.world;
    const std::uint32_t x = ctx.settler.x;
    const std::uint32_t y = ctx.settler.y;
    if (!CanPlantVineAt(ctx, x, y, TileOffset(x, y))) {
        ctx.settler.job = Job::WinegrowerWalkHome;
        return WalkToDoor(ctx);  // 0x4f4d46 -> 0x4f323b
    }
    world->MakeFieldTile(ctx.settler.x, ctx.settler.y);
    ctx.settler.job = Job::WinegrowerPlanted;
    ctx.Animate(0xe9);
    return JobResult::Next;
}

// 0xeb / 0xfc: at a ripe field: start harvesting.
JobResult StartHarvest(SettlerContext& ctx, std::uint8_t first, std::uint8_t last, Job harvest, std::uint32_t animation,
                       Job walkHome) {
    const std::uint8_t object = ctx.OwnTile().object;
    if (object < first || object > last) {
        ctx.settler.job = walkHome;
        return WalkToDoor(ctx);
    }
    ctx.settler.job = harvest;
    ctx.Animate(animation);
    ctx.settler.second_unit = 0;  // +0x17: harvest step
    return JobResult::Next;
}

// 0xec: two steps of rice harvest.
JobResult HarvestRice(SettlerContext& ctx) {
    const std::uint8_t step = ++ctx.settler.second_unit;
    if (step == 1) {
        ctx.Animate(0xe3);
        ctx.settler.slot = 2;
        return JobResult::Next;
    }
    if (step == 2) {
        ctx.OwnTile().object = kObjectRiceDone;
        ctx.settler.job = Job::RiceFarmerWalkHomeLoaded;
        return WalkToDoor(ctx);
    }
    return JobResult::Next;
}

// 0xfd: one step of vine harvest.
JobResult HarvestVine(SettlerContext& ctx) {
    const std::uint8_t step = ++ctx.settler.second_unit;
    if (step != 1) {
        return JobResult::Next;
    }
    ctx.settler.slot = 2;
    ctx.OwnTile().object = kObjectVineDone;
    ctx.settler.job = Job::WinegrowerWalkHomeLoaded;
    return WalkToDoor(ctx);
}

// 0xee / 0xf0: back at the rice farm.
JobResult RiceEnter(SettlerContext& ctx) {
    ctx.world->MoveSettlerToBuildingTileA(ctx.number);
    ctx.settler.job = Job::RiceFarmerRest;
    ctx.Animate(0xde);
    return JobResult::Next;
}

JobResult RiceArrive(SettlerContext& ctx) {
    if (ctx.settler.slot != 0) {
        ctx.settler.job = Job::RiceFarmerStore;
        ctx.Animate(0xe5);
        return JobResult::Next;
    }
    return RiceEnter(ctx);
}

// 0x104: back in the winery.
JobResult WineEnter(SettlerContext& ctx) {
    ctx.world->MoveSettlerToBuildingTileA(ctx.number);
    ctx.settler.job = Job::WinegrowerRest;
    ctx.Animate(0xe7);
    return JobResult::Next;
}

// 0xff: at the winery's door.
JobResult WineArrive(SettlerContext& ctx) {
    if (ctx.settler.slot == 0) {
        return WineEnter(ctx);
    }
    ctx.world->MoveSettlerToBuildingTileA(ctx.number);
    ctx.Animate(0xe7);
    ctx.settler.job = Job::WinegrowerEnterLoaded;
    return JobResult::Next;
}

// ------------------------------------------------------------------ workshops

// A workshop that turns two inputs into one product: the check (inputs
// there, output pile not full), take input A, take input B, produce, and
// either go on at once or wait. The take steps are separate cases below.
struct TwoInputWorkshop {
    Job first;  // the check's next job (take input A)
    std::uint32_t firstAnimation;
    Good product;
    Job again;  // inputs there after producing: take input A at once
    std::uint32_t againAnimation;
    Job wait;  // else: leave the work tile, check again
    std::uint32_t waitAnimation;
};

// 0x105..: coal and rice -> rice liquor.
constexpr TwoInputWorkshop kDistiller{Job::DistillerTakeCoal, 0xf2, G::RiceLiquor, Job::DistillerTakeCoalAgain, 0xf6,
                                      Job::DistillerEndRound, 0xf5};
// 0x10c..: water and grain -> beer.
constexpr TwoInputWorkshop kBrewer{Job::BrewerTakeWater, 0xf9, G::Beer, Job::BrewerTakeWaterAgain, 0xfd,
                                   Job::BrewerEndRound,  0xfc};
// 0x113..: coal and sulfur -> gunpowder.
constexpr TwoInputWorkshop kPowderMaker{
    Job::PowderMakerTakeCoal, 0x100, G::Gunpowder, Job::PowderMakerTakeCoalAgain, 0x104,
    Job::PowderMakerEndRound, 0x103};

bool InputsReady(SettlerContext& ctx) { return HasInput(ctx, 1) && HasInput(ctx, 2) && OutputHasRoom(ctx); }

// 0x120 / 0x121 / 0x122: waits until both inputs are there.
JobResult WorkshopCheck(SettlerContext& ctx, const TwoInputWorkshop& w) {
    if (!WantsWork(ctx) || !InputsReady(ctx)) {
        return WaitTen(ctx);
    }
    ReserveInput(ctx, 0);
    ReserveInput(ctx, 1);
    ctx.OwnTile().settler = static_cast<std::uint16_t>(ctx.number);
    ctx.settler.job = w.first;
    ctx.Animate(w.firstAnimation);
    return JobResult::Next;
}

JobResult WorkshopTake(SettlerContext& ctx, std::uint32_t pile, Good good, Job next, std::uint32_t animation) {
    TakeInput(ctx, pile, good);
    return NextStep(ctx, next, animation);
}

// 0x109 / 0x110 / 0x117: stores the product; goes on at once if the next
// inputs are there.
JobResult WorkshopProduce(SettlerContext& ctx, const TwoInputWorkshop& w) {
    StoreProduct(ctx, w.product);
    if (InputsReady(ctx) && WantsWork(ctx)) {
        ReserveInput(ctx, 0);
        ReserveInput(ctx, 1);
        ctx.settler.job = w.again;
        ctx.Animate(w.againAnimation);
    } else {
        ctx.settler.job = w.wait;
        ctx.Animate(w.waitAnimation);
    }
    return JobResult::Next;
}

// The charcoal burner needs five boards (input pile 0) per coal.
constexpr std::uint8_t kBoardsPerCoal = 5;

bool CharcoalInputsReady(CGameData* world, const Building& b) {
    return PileAt(world, b.piles[0]).amount >= kBoardsPerCoal && PileAt(world, b.pile_ring).amount <= kPileFull;
}

void ReserveFiveBoards(SettlerContext& ctx, std::uint32_t firstPile) {
    ctx.world->PileIncAmountLeaving(firstPile);
    for (int k = 1; k < kBoardsPerCoal; ++k) {
        ctx.world->PileIncAmountLeaving(ctx.Workplace().piles[0]);
    }
}

// 0x123.
JobResult CharcoalCheck(SettlerContext& ctx) {
    const Building& b = ctx.Workplace();
    if ((b.request_flags & kRequestWork) == 0) {
        ctx.settler.counter = kWaitTicks;
        return JobResult::Next;
    }
    if (!CharcoalInputsReady(ctx.world, b)) {
        return WaitTen(ctx);
    }
    ReserveFiveBoards(ctx, b.piles[0]);
    ctx.OwnTile().settler = static_cast<std::uint16_t>(ctx.number);
    ctx.settler.job = Job::CharcoalBurnerTakeBoard1;
    ctx.Animate(0x107);
    return JobResult::Next;
}

// 0x11c / 0x11f: the first board goes in; smoke rises from the building (MapEffects).
JobResult CharcoalFirstBoard(SettlerContext& ctx) {
    CGameData* const world = ctx.world;
    const std::uint32_t number = ctx.settler.building;
    const Building& b = BuildingAt(world, number);
    const std::uint32_t pile = b.piles[0];
    world->TakeGoodFromPile(pile);
    world->SubtractPlayerCounter(ctx.settler.owner, Value(G::Board), 1);
    ctx.settler.job = Job::CharcoalBurnerTakeBoard2;
    ctx.Animate(0x108);
    world->map_effects.SpawnWorkshopFire(g_gameTick, b.race, WorkshopFire::CharcoalBurner, number,
                                         EffectPlaceOf(world, b.x, b.y));
    return JobResult::Next;
}

// 0x127: the coal is done.
JobResult CharcoalProduce(SettlerContext& ctx) {
    StoreProduct(ctx, G::Coal);
    const Building& b = ctx.Workplace();
    if (CharcoalInputsReady(ctx.world, b) && (b.request_flags & kRequestWork) != 0) {
        ReserveFiveBoards(ctx, b.piles[0]);
        ctx.settler.job = Job::CharcoalBurnerTakeBoard1Again;
        ctx.Animate(0x10a);
    } else {
        ctx.settler.job = Job::CharcoalBurnerEndRound;
        ctx.Animate(0x109);
    }
    return JobResult::Next;
}

}  // namespace

// The jobs of the geologist, the pioneer, the rice farmer, the winegrower and the drink, gunpowder and charcoal
// workshops.
JobResult RunDrinkJobs(SettlerContext& ctx) {
    switch (static_cast<Job>(ctx.job)) {
    case Job::GeologistWork: return GeologistWork(ctx);
    case Job::GeologistDone:
    case Job::PioneerDone: return BackToIdle(ctx);
    case Job::PioneerWork: return PioneerWork(ctx);

    // Rice farmer.
    case Job::RiceFarmerGoIn: return StartWork(ctx, Job::RiceFarmerSearch);
    case Job::RiceFarmerSearch: return SearchField(ctx, kRiceSearchParams);
    case Job::RiceFarmerLeaveToPlant: return LeaveBuilding(ctx, 1, Job::RiceFarmerWalkToPlant);
    case Job::RiceFarmerPlant: return PlantRice(ctx);
    case Job::RiceFarmerPlanted:
        ctx.OwnTile().object = kObjectRicePlanted;
        ctx.settler.job = Job::RiceFarmerWalkHome;
        return WalkToDoor(ctx);
    case Job::RiceFarmerBackIn:  // 0xe9
    case Job::RiceFarmerRest: ctx.settler.job = Job::RiceFarmerSearch; return ReleaseTileAndRepeat(ctx);
    case Job::RiceFarmerLeaveToHarvest: return LeaveBuilding(ctx, 0, Job::RiceFarmerWalkToHarvest);
    case Job::RiceFarmerAtField:
        return StartHarvest(ctx, kObjectRiceRipeFirst, kObjectRiceRipeLast, Job::RiceFarmerHarvest, 0xe2,
                            Job::RiceFarmerWalkHome);
    case Job::RiceFarmerHarvest: return HarvestRice(ctx);
    case Job::RiceFarmerHome: return RiceArrive(ctx);  // 0xee
    case Job::RiceFarmerGoInAgain: return RiceEnter(ctx);
    case Job::RiceFarmerStore:
        StoreProduct(ctx, G::Rice);
        ctx.settler.job = Job::RiceFarmerGoInAgain;
        ctx.Animate(0xe6);
        ctx.settler.slot = 0;
        return JobResult::Next;

    // Winegrower.
    case Job::WinegrowerGoIn: return StartWork(ctx, Job::WinegrowerSearch);  // 0xf3
    case Job::WinegrowerSearch: return SearchField(ctx, kVineSearchParams);
    case Job::WinegrowerLeaveToPlant: return LeaveBuilding(ctx, 1, Job::WinegrowerWalkToPlant);
    case Job::WinegrowerPlant: return PlantVine(ctx);  // 0xf7
    case Job::WinegrowerPlanted:
        ctx.OwnTile().object = kObjectVinePlanted;
        ctx.settler.job = Job::WinegrowerWalkHome;
        return WalkToDoor(ctx);
    case Job::WinegrowerBackIn:  // 0xfa
    case Job::WinegrowerRest: ctx.settler.job = Job::WinegrowerSearch; return ReleaseTileAndRepeat(ctx);
    case Job::WinegrowerLeaveToHarvest: return LeaveBuilding(ctx, 0, Job::WinegrowerWalkToHarvest);
    case Job::WinegrowerAtField:
        return StartHarvest(ctx, kObjectVineRipeFirst, kObjectVineRipeLast, Job::WinegrowerHarvest, 0xeb,
                            Job::WinegrowerWalkHome);
    case Job::WinegrowerHarvest: return HarvestVine(ctx);
    case Job::WinegrowerHome: return WineArrive(ctx);  // 0xff
    case Job::WinegrowerEnterLoaded:
        ctx.world->MoveSettlerToBuildingTileB(ctx.number);
        ctx.settler.job = Job::WinegrowerStore;
        ctx.Animate(0xee);
        return JobResult::Next;
    case Job::WinegrowerStore:
        StoreProduct(ctx, G::Wine);
        ctx.settler.job = Job::WinegrowerGoInAgain;
        ctx.Animate(0xef);
        ctx.settler.slot = 0;
        return JobResult::Next;
    case Job::WinegrowerGoInAgain: return WineEnter(ctx);

    // Distiller, brewer, powder maker.
    case Job::DistillerGoIn: return StartAtWorkplace(ctx, Job::DistillerCheck);      // 0x105
    case Job::BrewerGoIn: return StartAtWorkplace(ctx, Job::BrewerCheck);            // 0x10c
    case Job::PowderMakerGoIn: return StartAtWorkplace(ctx, Job::PowderMakerCheck);  // 0x113
    case Job::DistillerCheck: return WorkshopCheck(ctx, kDistiller);
    case Job::BrewerCheck: return WorkshopCheck(ctx, kBrewer);
    case Job::PowderMakerCheck: return WorkshopCheck(ctx, kPowderMaker);
    case Job::DistillerTakeCoal:  // 0x107
    case Job::DistillerTakeCoalAgain: return WorkshopTake(ctx, 1, G::Coal, Job::DistillerTakeRice, 0xf3);
    case Job::DistillerTakeRice: return WorkshopTake(ctx, 0, G::Rice, Job::DistillerProduce, 0xf4);
    case Job::DistillerProduce: return WorkshopProduce(ctx, kDistiller);
    case Job::DistillerEndRound: return LeaveTile(ctx, Job::DistillerCheck);
    case Job::BrewerTakeWater:  // 0x10e
    case Job::BrewerTakeWaterAgain: return WorkshopTake(ctx, 1, G::Water, Job::BrewerTakeGrain, 0xfa);
    case Job::BrewerTakeGrain: return WorkshopTake(ctx, 0, G::Grain, Job::BrewerProduce, 0xfb);
    case Job::BrewerProduce: return WorkshopProduce(ctx, kBrewer);
    case Job::BrewerEndRound: return LeaveTile(ctx, Job::BrewerCheck);
    case Job::PowderMakerTakeCoal:  // 0x115
    case Job::PowderMakerTakeCoalAgain: return WorkshopTake(ctx, 0, G::Coal, Job::PowderMakerTakeSulfur, 0x101);
    case Job::PowderMakerTakeSulfur: return WorkshopTake(ctx, 1, G::Sulfur, Job::PowderMakerProduce, 0x102);
    case Job::PowderMakerProduce: return WorkshopProduce(ctx, kPowderMaker);
    case Job::PowderMakerEndRound: return LeaveTile(ctx, Job::PowderMakerCheck);

    // Charcoal burner.
    case Job::CharcoalBurnerGoIn: return StartAtWorkplace(ctx, Job::CharcoalBurnerCheck);  // 0x11a
    case Job::CharcoalBurnerCheck: return CharcoalCheck(ctx);
    case Job::CharcoalBurnerTakeBoard1:  // 0x11c
    case Job::CharcoalBurnerTakeBoard1Again: return CharcoalFirstBoard(ctx);
    case Job::CharcoalBurnerTakeBoard2: return WorkshopTake(ctx, 0, G::Board, Job::CharcoalBurnerTakeBoard3, 0x10b);
    case Job::CharcoalBurnerTakeBoard3: return WorkshopTake(ctx, 0, G::Board, Job::CharcoalBurnerTakeBoard4, 0x10c);
    case Job::CharcoalBurnerTakeBoard4: return WorkshopTake(ctx, 0, G::Board, Job::CharcoalBurnerTakeBoard5, 0x10d);
    case Job::CharcoalBurnerTakeBoard5: return WorkshopTake(ctx, 0, G::Board, Job::CharcoalBurnerProduce, 0x10e);
    case Job::CharcoalBurnerProduce: return CharcoalProduce(ctx);
    case Job::CharcoalBurnerEndRound: return LeaveTile(ctx, Job::CharcoalBurnerCheck);
    default: return JobResult::Next;  // not a job of this family (kJobFamily)
    }
}

}  // namespace s3re::game::settler_jobs

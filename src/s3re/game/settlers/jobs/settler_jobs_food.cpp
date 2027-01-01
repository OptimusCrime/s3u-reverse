// UpdateSettlers: the weapon smith and the food workers (settler_jobs.h): the weapon smith (jobs 0x6c, 0x75, 0x83..0x88),
// the pig farm and the donkey farm (0x6e, 0x77, 0xc8..0xcd; 0x131, 0x132, 0xce..0xd3), the butcher (0x6f, 0x78,
// 0xc3..0xc7), the farmer (0x70, 0x79, 0x8f..0x9d), the miller (0x71, 0x7a, 0x9e..0xa2), the baker (0x72, 0x7b,
// 0xa3..0xa8), the fisher (0x6d, 0x76, 0xb1..0xb9) and the waterworker (0x73, 0x7c, 0xba..0xc2).
//
// Most workshops follow one cycle: a start job counts the worker in at its building (kind byte +0x19) and goes to the
// "take inputs" job; that one waits (counter 10) unless the building wants to work (request flag bit 0), its input piles
// hold goods and its output pile has room, reserves the inputs, puts the worker on its tile and starts the first
// animation; then one job per animation: consume each input, produce, and either reserve the next inputs at once or leave
// the tile and start over. Farmer, fisher and waterworker instead search the offset table around their work spot
// (Building::work_x/y) for a field, a fishing spot or a well, walk there, work, and walk back.
#include "game/environment/map_effects.h"
#include "game/enums/goods.h"
#include "game/enums/job_ids.h"
#include "game/enums/objects.h"
#include "game/enums/settler_types.h"
#include "game/enums/terrain.h"
#include "game/settlers/jobs/settler_jobs.h"
#include "game/world.h"

#include <vector>

namespace s3re::game::settler_jobs {

namespace {

using layout::TimerType;
constexpr std::uint32_t kMillRunning = 2;  // Building::request_flags of a mill

constexpr std::uint8_t kTileNotFree = layout::kTileBlocked | layout::kTileBuildingFootprint;
constexpr std::uint32_t kSearchSteps = 50;  // offset table entries tried per search
constexpr std::uint32_t kMaxSlope = 7;      // TileSlope below this: flat enough for a field

// The weapon smith's output: per weapon an area setting triple (goods_ordered:
// ordered units, goods_share: share, goods_made: made so far), indexed by the
// goods number.
constexpr std::uint32_t kWeapons[3] = {Value(Good::Sword), Value(Good::Bow), Value(Good::Spear)};

// ------------------------------------------------------------------ helpers

// The worker occupies (n) or leaves (0) its tile.
void OccupyTile(const SettlerContext& ctx) { ctx.OwnTile().settler = static_cast<std::uint16_t>(ctx.number); }

// 0x4f73bb: leaves the tile and runs again with the next job.
JobResult RestartNow(SettlerContext& ctx, Job job) {
    LeaveTile(ctx, job);
    return JobResult::Again;
}

// 0x4ece3b: a worker that searches (farmer, fisher, waterworker) starts, its search (Settler::next) from the beginning.
JobResult StartSearching(SettlerContext& ctx, Job first) {
    ctx.settler.next = 0;
    return StartAtWorkplace(ctx, first);
}

// 0x4f4328 (drinks range): counter 0, walk to the building's door.
JobResult WalkHome(SettlerContext& ctx, Job job) {
    ctx.settler.job = job;
    return WalkToDoor(ctx);
}

// Shows the fire or smoke of the settler's workshop.
void SpawnWorkshopFire(const SettlerContext& ctx, WorkshopFire kind) {
    const Building& building = ctx.Workplace();
    ctx.world->map_effects.SpawnWorkshopFire(g_gameTick, building.race, kind, ctx.settler.building,
                                             EffectPlaceOf(ctx.world, building.x, building.y));
}

// ------------------------------------------------------------ weapon smith

// The three weapon piles (at the door, right and left of it) hold at most
// 7 units together.
bool WeaponPilesHaveRoom(CGameData* world, const Building& building) {
    const std::uint32_t x = building.door_x;
    const std::uint32_t y = building.door_y;
    const std::uint32_t units = std::uint32_t{PileAt(world, TileAt(world, x, y).object_number).amount} +
                                PileAt(world, TileAt(world, x + 1, y).object_number).amount +
                                PileAt(world, TileAt(world, x - 1, y).object_number).amount;
    return units <= kPileFull;
}

// The door's area has a weapon ordered (goods_ordered) or a share set
// (goods_share).
bool AreaWantsWeapons(CGameData* world, const Building& building) {
    const Area& area = AreaAt(world, TileAt(world, building.door_x, building.door_y).area);
    bool wanted = false;
    for (const std::uint32_t weapon : kWeapons) {
        wanted = wanted || area.goods_ordered[weapon] != 0 || area.goods_share[weapon] != 0;
    }
    return wanted;
}

// Job 0x75: take coal and iron, if the three weapon piles at the door have room and the area has weapons ordered or a
// share set.
JobResult WeaponSmithTakeInputs(SettlerContext& ctx) {
    if (!WantsWork(ctx)) {
        return WaitTen(ctx);
    }
    if (!HasInput(ctx, 1) || !HasInput(ctx, 2)) {
        return WaitTen(ctx);
    }
    if (!WeaponPilesHaveRoom(ctx.world, ctx.Workplace()) || !AreaWantsWeapons(ctx.world, ctx.Workplace())) {
        return WaitTen(ctx);
    }
    ReserveInput(ctx, 0);
    ReserveInput(ctx, 1);
    OccupyTile(ctx);
    return NextStep(ctx, Job::WeaponSmithTakeCoal, 131);
}

// Job 0x86: a weapon is done. Ordered weapons first (sword, bow, spear: area goods_ordered, counted down); otherwise the
// weapon whose made count (goods_made) is lowest relative to its share (goods_share). The weapon goes on its pile at the
// door (sword at the door, bow left of it, spear right of it). Then the next inputs, as job 0x75.
JobResult WeaponSmithFinish(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    const Building& b = ctx.Workplace();
    const std::uint32_t doorX = b.door_x;
    const std::uint32_t doorY = b.door_y;
    const std::uint32_t areaNumber = TileAt(world, doorX, doorY).area;
    Area& area = AreaAt(world, areaNumber);
    std::uint32_t choice = 3;
    for (std::uint32_t k = 0; k < 3 && choice == 3; ++k) {
        if (area.goods_ordered[kWeapons[k]] != 0) {
            --area.goods_ordered[kWeapons[k]];
            choice = k;
        }
    }
    if (choice == 3) {
        // 0x4f0f03: (made * 256 + 128) / share, -1 without a share;
        // compared unsigned, ties go to the earlier weapon.
        std::uint32_t ratio[3];
        for (std::uint32_t k = 0; k < 3; ++k) {
            const std::int32_t share = area.goods_share[kWeapons[k]];
            ratio[k] = share == 0 ? 0xffffffffu
                                  : static_cast<std::uint32_t>(
                                        (static_cast<std::int32_t>(area.goods_made[kWeapons[k]]) * 256 + 128) / share);
        }
        choice = ratio[0] <= ratio[1] && ratio[0] <= ratio[2] ? 0 : ratio[1] <= ratio[2] ? 1 : 2;
        if (area.goods_made[kWeapons[choice]] == 0xff) {
            world->ClearAreaGoodsMade(areaNumber);
        }
        ++area.goods_made[kWeapons[choice]];
    }
    // Sword: the door tile; bow: x - 1; spear: x + 1 (0x4f0b88, 0x4f0c32,
    // 0x4f0cdc). The pile is read again after PileIncAmountComing.
    const auto pileTile = [&]() -> Tile& {
        const Building& building = ctx.Workplace();
        const std::uint32_t x = building.door_x + (choice == 1 ? 0xffffffffu : choice == 2 ? 1u : 0u);
        return TileAt(world, x, building.door_y);
    };
    world->PileIncAmountComing(pileTile().object_number);
    world->AddGoodsToPile(pileTile().object_number);
    CountProduct(ctx, kWeapons[choice]);
    // 0x4f0d92: the next inputs.
    if (HasInput(ctx, 1) && HasInput(ctx, 2) && WantsWork(ctx) && WeaponPilesHaveRoom(world, ctx.Workplace()) &&
        AreaWantsWeapons(world, ctx.Workplace())) {
        ReserveInput(ctx, 0);
        ReserveInput(ctx, 1);
        return NextStep(ctx, Job::WeaponSmithTakeCoalAgain, 136);
    }
    return NextStep(ctx, Job::WeaponSmithEndRound, 135);  // 0x4f0ee4, 0x4f106c
}

JobResult RunWeaponSmith(SettlerContext& ctx, Job job) {
    switch (job) {
    case Job::WeaponSmithGoIn: return StartAtWorkplace(ctx, Job::WeaponSmithTakeInputs);  // 0x6c
    case Job::WeaponSmithTakeInputs: return WeaponSmithTakeInputs(ctx);
    case Job::WeaponSmithTakeCoal:  // 0x83 and 0x88: coal
    case Job::WeaponSmithTakeCoalAgain: TakeInput(ctx, 0, Good::Coal); return NextStep(ctx, Job::WeaponSmithWork, 132);
    case Job::WeaponSmithWork: return NextStep(ctx, Job::WeaponSmithTakeIron, 133);  // 0x84
    case Job::WeaponSmithTakeIron:                                                   // 0x85: iron, and the forge
        TakeInput(ctx, 1, Good::Iron);
        NextStep(ctx, Job::WeaponSmithFinish, 134);
        SpawnWorkshopFire(ctx, WorkshopFire::Weaponsmith);
        return JobResult::Next;
    case Job::WeaponSmithFinish: return WeaponSmithFinish(ctx);
    case Job::WeaponSmithEndRound: return LeaveTile(ctx, Job::WeaponSmithTakeInputs);  // 0x87
    default: return JobResult::Next;  // not a job of this family (kJobFamily)
    }
}

// ------------------------------------------- pig farm (0x77) and donkey farm (0x132)

// Jobs 0x77 / 0x132: feed (grain and water) while fewer than `animals` animals are in the pen (kind byte +0x1d), or
// take one out once it is full. Only the pig farm (`pileOutput`) checks its output pile; the donkeys walk out.
JobResult FarmTakeInputs(SettlerContext& ctx, bool pileOutput, std::uint8_t animals, Job feedJob,
                         std::uint32_t feedAnimation, Job takeOutJob, std::uint32_t takeOutAnimation) {
    if (!WantsWork(ctx)) {
        return WaitTen(ctx);
    }
    if (HasInput(ctx, 1) && HasInput(ctx, 2) && !(pileOutput && !OutputHasRoom(ctx)) &&
        ctx.Workplace().kind_bytes[4] < animals) {
        ReserveInput(ctx, 0);
        ReserveInput(ctx, 1);
        OccupyTile(ctx);
        return NextStep(ctx, feedJob, feedAnimation);
    }
    if (ctx.Workplace().kind_bytes[4] != animals) {
        return WaitTen(ctx);
    }
    OccupyTile(ctx);
    return NextStep(ctx, takeOutJob, takeOutAnimation);
}

// Jobs 0xca / 0xd0: fed; with chance the pen gets an animal more (Random above `threshold`).
JobResult FarmFed(SettlerContext& ctx, Job job, std::uint16_t threshold) {
    ctx.OwnTile().settler = 0;
    ctx.settler.job = job;
    ctx.settler.counter = 0;
    const auto roll = ctx.world->Random();
    if (roll > threshold) {
        ++ctx.Workplace().kind_bytes[4];
    }
    return JobResult::Next;
}

JobResult TakeOutAnimal(SettlerContext& ctx, Job job, std::uint32_t animation) {
    --ctx.Workplace().kind_bytes[4];
    return NextStep(ctx, job, animation);
}

JobResult RunAnimalFarms(SettlerContext& ctx, Job job) {
    switch (job) {
    // Pig farm.
    case Job::PigFarmGoIn: return StartAtWorkplace(ctx, Job::PigFarmTakeInputs);  // 0x6e
    case Job::PigFarmTakeInputs:
        return FarmTakeInputs(ctx, true, 5, Job::PigFarmTakeGrain, 181, Job::PigFarmTakeOut, 184);
    case Job::PigFarmTakeGrain:
        TakeInput(ctx, 0, Good::Grain);
        return NextStep(ctx, Job::PigFarmTakeWater, 182);                                                    // 0xc8
    case Job::PigFarmTakeWater: TakeInput(ctx, 1, Good::Water); return NextStep(ctx, Job::PigFarmFed, 183);  // 0xc9
    case Job::PigFarmFed: return FarmFed(ctx, Job::PigFarmTakeInputs, 15000);
    case Job::PigFarmTakeOut: return TakeOutAnimal(ctx, Job::PigFarmStorePig, 185);                            // 0xcb
    case Job::PigFarmStorePig: StoreProduct(ctx, Good::Pig); return NextStep(ctx, Job::PigFarmEndRound, 186);  // 0xcc
    case Job::PigFarmEndRound:
        return LeaveTile(ctx, Job::PigFarmTakeInputs);  // 0xcd
    // Donkey farm: the animal walks out (SpawnSettlersAround, type donkey).
    case Job::DonkeyFarmGoIn: return StartAtWorkplace(ctx, Job::DonkeyFarmTakeInputs);  // 0x131
    case Job::DonkeyFarmTakeInputs:
        return FarmTakeInputs(ctx, false, 3, Job::DonkeyFarmTakeGrain, 206, Job::DonkeyFarmTakeOut, 209);
    case Job::DonkeyFarmTakeGrain:
        TakeInput(ctx, 0, Good::Grain);
        return NextStep(ctx, Job::DonkeyFarmTakeWater, 207);  // 0xce
    case Job::DonkeyFarmTakeWater:
        TakeInput(ctx, 1, Good::Water);
        return NextStep(ctx, Job::DonkeyFarmFed, 208);  // 0xcf
    case Job::DonkeyFarmFed: return FarmFed(ctx, Job::DonkeyFarmTakeInputs, 30000);
    case Job::DonkeyFarmTakeOut: return TakeOutAnimal(ctx, Job::DonkeyFarmRelease, 210);  // 0xd1
    case Job::DonkeyFarmRelease: {                                                        // 0xd2
        const Building& building = ctx.Workplace();
        ctx.world->SpawnSettlersAround(1, Value(SettlerType::Donkey), ctx.settler.owner, building.door_x,
                                       building.door_y);
        return NextStep(ctx, Job::DonkeyFarmEndRound, 211);
    }
    case Job::DonkeyFarmEndRound: return LeaveTile(ctx, Job::DonkeyFarmTakeInputs);  // 0xd3
    default: return JobResult::Next;  // not a job of this family (kJobFamily)
    }
}

// ------------------------------------------------ butcher, miller, baker

// "Take inputs" of the butcher (0x78, 0x4f17bb; one input) and the baker
// (0x7b, 0x4f2742; two inputs); the miller (0x7a, 0x4f22e0) is the
// butcher's shape.
JobResult TakeInputs(SettlerContext& ctx, std::uint32_t inputs, Job job, std::uint32_t animation) {
    if (!WantsWork(ctx)) {
        return WaitTen(ctx);
    }
    if (!HasInput(ctx, 1) || (inputs == 2 && !HasInput(ctx, 2))) {
        return WaitTen(ctx);
    }
    if (!OutputHasRoom(ctx)) {
        return WaitTen(ctx);
    }
    ReserveInput(ctx, 0);
    if (inputs == 2) {
        ReserveInput(ctx, 1);
    }
    OccupyTile(ctx);
    return NextStep(ctx, job, animation);
}

// Produce, then reserve the next inputs at once (`again`) if the building still can work, else leave (`done`): butcher
// 0xc5, miller 0xa0, baker 0xa6.
JobResult ProduceAndContinue(SettlerContext& ctx, Good good, std::uint32_t inputs, Job again,
                             std::uint32_t againAnimation, Job done, std::uint32_t doneAnimation) {
    StoreProduct(ctx, good);
    if (HasInput(ctx, 1) && (inputs == 1 || HasInput(ctx, 2)) && OutputHasRoom(ctx) && WantsWork(ctx)) {
        ReserveInput(ctx, 0);
        if (inputs == 2) {
            ReserveInput(ctx, 1);
        }
        return NextStep(ctx, again, againAnimation);
    }
    return NextStep(ctx, done, doneAnimation);
}

// Jobs 0x9e / 0xa2 (0x4f23a9, 0x4f261f, identical): the miller grinds:
// grain and the mill's sails.
JobResult MillerGrind(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    const std::uint32_t number = ctx.settler.building;
    const Building& building = BuildingAt(world, number);
    TakeInput(ctx, 0, Good::Grain);
    NextStep(ctx, Job::MillerWork, 162);
    world->map_effects.SpawnMillSails(g_gameTick, building.race, number, EffectPlaceOf(world, building.x, building.y));
    // While the sails turn, a bit of the mill is set that only construction sites need; nothing reads it here.
    const std::uint32_t start = static_cast<std::uint32_t>(g_millRunningTicks[Value(building.race)]);
    const std::uint32_t duration = static_cast<std::uint32_t>(g_millRunningTicks[Value(building.race) + 4]);
    world->AddTimer(TimerType::BuildingRequests, start, {number, kMillRunning, 0xff});
    world->AddTimer(TimerType::BuildingRequests, start + duration - 1, {number, 0, ~kMillRunning});
    return JobResult::Next;
}

JobResult RunMills(SettlerContext& ctx, Job job) {
    switch (job) {
    // Butcher.
    case Job::ButcherGoIn: return StartAtWorkplace(ctx, Job::ButcherTakeInputs);  // 0x6f
    case Job::ButcherTakeInputs: return TakeInputs(ctx, 1, Job::ButcherTakePig, 175);
    case Job::ButcherTakePig:  // 0xc3 and 0xc7
    case Job::ButcherTakePigAgain: TakeInput(ctx, 0, Good::Pig); return NextStep(ctx, Job::ButcherWork, 176);
    case Job::ButcherWork: return NextStep(ctx, Job::ButcherStoreMeat, 177);  // 0xc4
    case Job::ButcherStoreMeat:
        return ProduceAndContinue(ctx, Good::Meat, 1, Job::ButcherTakePigAgain, 179, Job::ButcherEndRound, 178);
    case Job::ButcherEndRound:
        return LeaveTile(ctx, Job::ButcherTakeInputs);  // 0xc6
    // Miller.
    case Job::MillerGoIn: return StartAtWorkplace(ctx, Job::MillerTakeInputs);  // 0x71
    case Job::MillerTakeInputs: return TakeInputs(ctx, 1, Job::MillerGrind, 161);
    case Job::MillerGrind:
    case Job::MillerGrindAgain: return MillerGrind(ctx);
    case Job::MillerWork: return NextStep(ctx, Job::MillerStoreFlour, 163);  // 0x9f
    case Job::MillerStoreFlour:
        return ProduceAndContinue(ctx, Good::Flour, 1, Job::MillerGrindAgain, 165, Job::MillerEndRound, 164);
    case Job::MillerEndRound:
        return LeaveTile(ctx, Job::MillerTakeInputs);  // 0xa1
    // Baker.
    case Job::BakerGoIn: return StartAtWorkplace(ctx, Job::BakerTakeInputs);  // 0x72
    case Job::BakerTakeInputs: return TakeInputs(ctx, 2, Job::BakerTakeWater, 166);
    case Job::BakerTakeWater:  // 0xa3 and 0xa8: water
    case Job::BakerTakeWaterAgain: TakeInput(ctx, 1, Good::Water); return NextStep(ctx, Job::BakerTakeFlour, 167);
    case Job::BakerTakeFlour:  // 0xa4: flour, and smoke from the oven
        TakeInput(ctx, 0, Good::Flour);
        NextStep(ctx, Job::BakerWork, 168);
        SpawnWorkshopFire(ctx, WorkshopFire::Baker);
        return JobResult::Next;
    case Job::BakerWork: return NextStep(ctx, Job::BakerStoreBread, 169);  // 0xa5
    case Job::BakerStoreBread:
        return ProduceAndContinue(ctx, Good::Bread, 2, Job::BakerTakeWaterAgain, 171, Job::BakerEndRound, 170);
    case Job::BakerEndRound: return LeaveTile(ctx, Job::BakerTakeInputs);  // 0xa7
    default: return JobResult::Next;                                       // not a job of this family (kJobFamily)
    }
}

// ------------------------------------------------------------------ farmer

// A free, flat grass tile with its six neighbours free (no landscape
// object, no pile or building, not blocked): a field can be sown here (the
// checks of 0x4f1bfa and 0x4f1eba..0x4f1fef). TileSlope runs
// only if everything else passes.
bool CanSow(CGameData* world, std::uint32_t x, std::uint32_t y) {
    const std::int32_t around[7][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, -1}};
    for (const auto& d : around) {
        const Tile& tile = TileAt(world, x + d[0], y + d[1]);
        if (tile.object != 0 || tile.object_number != 0) {
            return false;
        }
    }
    for (const auto& d : around) {
        if ((TileAt(world, x + d[0], y + d[1]).flags & kTileNotFree) != 0) {
            return false;
        }
    }
    if ((TileAt(world, x, y).terrain & kTerrainClassMask) != kTerrainClassGrass) {
        return false;
    }
    return world->TileSlope(x, y) < kMaxSlope;
}

bool SameAreaAsDoor(CGameData* world, const Building& building, std::uint32_t x, std::uint32_t y) {
    return TileAt(world, x, y).area == TileAt(world, building.door_x, building.door_y).area;
}

// The search position: Settler::next walks through the offset table around
// the work spot, kSearchSteps entries per try; it advances by the entries
// tried (at least one) and wraps at `wrap`.
void AdvanceSearch(SettlerContext& ctx, std::uint32_t tried, std::uint16_t wrap) {
    ctx.settler.next = static_cast<std::uint16_t>(ctx.settler.next + tried);
    if (tried == 0) {
        ctx.settler.next = static_cast<std::uint16_t>(ctx.settler.next + 1);
    }
    if (ctx.settler.next >= wrap) {
        ctx.settler.next = 0;
    }
}

const layout::MapOffset& SearchOffset(CGameData* world, const Settler& settler, std::uint32_t k) {
    return *(world->offsets + (std::uint32_t{settler.next} + k));
}

// Job 0x79: look for a ripe field to harvest (while the output pile has room) or a tile to sow, then walk there.
JobResult FarmerSearch(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    if (!WantsWork(ctx)) {
        return WaitTen(ctx);
    }
    enum class Found { Nothing, Sow, Harvest };
    Found found = Found::Nothing;
    std::uint32_t k = 0;
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    for (; k < kSearchSteps; ++k) {
        const Building& building = ctx.Workplace();
        const layout::MapOffset& offset = SearchOffset(world, ctx.settler, k);
        x = building.work_x + static_cast<std::uint32_t>(offset.dx);
        y = building.work_y + static_cast<std::uint32_t>(offset.dy);
        const std::uint32_t last = world->map_size - 1;
        if (x < 1 || x >= last || y < 1 || y >= last) {
            continue;
        }
        if (OutputHasRoom(ctx)) {
            const std::uint8_t object = TileAt(world, x, y).object;
            if (object >= kObjectGrainRipeFirst && object <= kObjectGrainRipeLast &&
                SameAreaAsDoor(world, building, x, y)) {
                found = Found::Harvest;
                break;
            }
        }
        if (!SameAreaAsDoor(world, building, x, y)) {
            continue;
        }
        if (CanSow(world, x, y)) {
            found = Found::Sow;
            break;
        }
    }
    AdvanceSearch(ctx, k, 300);
    if (found == Found::Nothing) {
        return WaitTen(ctx);
    }
    ctx.settler.counter = 1;
    ctx.settler.next = 0;
    if (!world->CanSettlerEnterTile(x, y, ctx.settler.owner, Value(ctx.settler.art))) {
        return JobResult::Next;
    }
    OccupyTile(ctx);
    ctx.SetTarget(x, y);
    return found == Found::Harvest ? NextStep(ctx, Job::FarmerLeaveToHarvest, 160)
                                   : NextStep(ctx, Job::FarmerLeaveToSow, 155);
}

// Job 0x91: sow the field here (seven terrain patches), or walk home if the tile no longer fits.
JobResult FarmerSow(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    if (!CanSow(world, ctx.settler.x, ctx.settler.y)) {
        return WalkHome(ctx, Job::FarmerWalkHome);
    }
    const std::int32_t patches[7][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, -1}};
    for (const auto& d : patches) {
        const std::uint32_t x = ctx.settler.x + d[0];
        const std::uint32_t y = ctx.settler.y + d[1];
        world->MakeFieldTile(x, y);
    }
    return NextStep(ctx, Job::FarmerSown, 156);
}

// Job 0x97: harvest in two steps (Settler +0x17 counts them).
JobResult FarmerHarvest(SettlerContext& ctx) {
    const auto step = static_cast<std::uint8_t>(ctx.settler.food + 1);
    ctx.settler.food = step;
    if (step == 1) {
        ctx.Animate(159);
        ctx.settler.slot = 2;
        return JobResult::Next;
    }
    if (step == 2) {
        ctx.OwnTile().object = kObjectGrainDone;
        return WalkHome(ctx, Job::FarmerWalkHomeLoaded);
    }
    return JobResult::Next;
}

// Go into the building (MoveSettlerToBuildingTileA): 0x4f221a, 0x4f2eda,
// 0x4f3294.
JobResult GoIn(SettlerContext& ctx, Job job, std::uint32_t animation) {
    ctx.world->MoveSettlerToBuildingTileA(ctx.number);
    return NextStep(ctx, job, animation);
}

// Back at the building: drop the grain if it carries one (Settler::slot), else go in.
JobResult ComeHome(SettlerContext& ctx, Job deliver, std::uint32_t deliverAnimation, Job goIn,
                   std::uint32_t goInAnimation) {
    if (ctx.settler.slot != 0) {
        return NextStep(ctx, deliver, deliverAnimation);
    }
    return GoIn(ctx, goIn, goInAnimation);
}

JobResult RunFarmer(SettlerContext& ctx, Job job) {
    switch (job) {
    case Job::FarmerGoIn: return StartSearching(ctx, Job::FarmerSearch);  // 0x70
    case Job::FarmerSearch: return FarmerSearch(ctx);
    case Job::FarmerLeaveToSow:  // 0x8f: walk out to sow
        ctx.world->MoveSettlerToBuildingTileB(ctx.number);
        ctx.settler.slot = 1;
        ctx.settler.counter = 0;
        ctx.settler.job = Job::FarmerWalkToSow;
        return JobResult::Again;
    case Job::FarmerSow: return FarmerSow(ctx);
    case Job::FarmerSown:  // 0x92: sown
        ctx.OwnTile().object = kObjectGrainSown;
        return WalkHome(ctx, Job::FarmerWalkHome);
    case Job::FarmerBackIn:  // 0x94 and 0x9d
    case Job::FarmerRest: return RestartNow(ctx, Job::FarmerSearch);
    case Job::FarmerLeaveToHarvest:  // 0x95: walk out to harvest
        ctx.world->MoveSettlerToBuildingTileB(ctx.number);
        ctx.settler.slot = 0;
        ctx.settler.counter = 0;
        ctx.settler.job = Job::FarmerWalkToHarvest;
        return JobResult::Again;
    case Job::FarmerAtField: {  // 0x96: at the field, still ripe?
        const std::uint8_t object = ctx.OwnTile().object;
        if (object < kObjectGrainRipeFirst || object > kObjectGrainRipeLast) {
            return WalkHome(ctx, Job::FarmerWalkHome);
        }
        NextStep(ctx, Job::FarmerHarvest, 158);
        ctx.settler.food = 0;
        return JobResult::Next;
    }
    case Job::FarmerHarvest: return FarmerHarvest(ctx);
    case Job::FarmerHome: return ComeHome(ctx, Job::FarmerStore, 172, Job::FarmerRest, 121);  // 0x99
    case Job::FarmerGoInAgain: return GoIn(ctx, Job::FarmerRest, 121);                        // 0x9b
    case Job::FarmerStore:  // 0x9a: the grain onto the pile
        StoreProduct(ctx, Good::Grain);
        NextStep(ctx, Job::FarmerGoInAgain, 173);
        ctx.settler.slot = 0;
        return JobResult::Next;
    default: return JobResult::Next;  // not a job of this family (kJobFamily)
    }
}

// ------------------------------------------------------------------ fisher

// A tile next to water: one of its six neighbours has terrain class 0.
bool NextToWater(CGameData* world, std::uint32_t x, std::uint32_t y) {
    const std::int32_t around[6][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, 1}};
    for (const auto& d : around) {
        if ((TileAt(world, x + d[0], y + d[1]).terrain & kTerrainClassMask) == kTerrainClassWater) {
            return true;
        }
    }
    return false;
}

// Job 0x76: look for a shore tile next to water in the building's area, then walk there.
JobResult FisherSearch(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    if (!WantsWork(ctx)) {
        return WaitTen(ctx);
    }
    if (!OutputHasRoom(ctx)) {
        return WaitTen(ctx);
    }
    bool found = false;
    std::uint32_t k = 0;
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    for (; k < kSearchSteps; ++k) {
        const Building& building = ctx.Workplace();
        const layout::MapOffset& offset = SearchOffset(world, ctx.settler, k);
        x = building.work_x + static_cast<std::uint32_t>(offset.dx);
        y = building.work_y + static_cast<std::uint32_t>(offset.dy);
        if (world->IsOnMap(x, y) == 0) {
            continue;
        }
        if ((TileAt(world, x, y).terrain & kTerrainClassMask) != kTerrainClassShore ||
            !SameAreaAsDoor(world, ctx.Workplace(), x, y)) {
            continue;
        }
        if (NextToWater(world, x, y)) {
            found = true;
            break;
        }
    }
    AdvanceSearch(ctx, k, 2000);
    if (!found) {
        return WaitTen(ctx);
    }
    OccupyTile(ctx);
    ctx.SetTarget(x, y);
    return NextStep(ctx, Job::FisherLeave, 191);
}

// Job 0xb3: at the shore: cast towards a random water neighbour (turning until one is water). A catch (Random & 7 below
// the tile's resources, which it lowers) is remembered in Settler::slot (8 = fish); the animation is the direction +
// 192 (catch) or + 198. Without water around: walk home (job 0xb5).
JobResult FisherCast(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    if (!NextToWater(world, ctx.settler.x, ctx.settler.y)) {
        return WalkHome(ctx, Job::FisherWalkHome);
    }
    std::uint32_t direction = world->RandomBelow6();
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    for (;;) {
        x = NeighbourX(ctx.settler.x, direction);
        y = NeighbourY(ctx.settler.y, direction);
        if ((TileAt(world, x, y).terrain & kTerrainClassMask) == kTerrainClassWater) {
            break;
        }
        direction = NextDirection(direction);
    }
    std::uint8_t& fish = TileAt(world, x, y).resources;
    const auto roll = static_cast<std::uint16_t>(world->Random() & 7);
    std::uint32_t animation = 0;
    if (roll < fish) {
        ctx.settler.slot = Value(Good::Fish);
        --fish;
        animation = direction + 192;
    } else {
        ctx.settler.slot = 0;
        animation = direction + 198;
    }
    ctx.Animate(animation);
    ctx.settler.job = Job::FisherCastDone;
    return JobResult::Next;
}

JobResult RunFisher(SettlerContext& ctx, Job job) {
    switch (job) {
    case Job::FisherGoIn: return StartSearching(ctx, Job::FisherSearch);  // 0x6d
    case Job::FisherSearch: return FisherSearch(ctx);
    case Job::FisherLeave:  // 0xb1: walk out
        ctx.world->MoveSettlerToBuildingTileB(ctx.number);
        ctx.settler.counter = 0;
        ctx.settler.job = Job::FisherWalkToWater;
        return JobResult::Again;
    case Job::FisherCast: return FisherCast(ctx);
    case Job::FisherCastDone: return WalkHome(ctx, Job::FisherWalkHome);                      // 0xb4
    case Job::FisherHome: return ComeHome(ctx, Job::FisherStore, 204, Job::FisherRest, 118);  // 0xb6
    case Job::FisherGoInAgain: return GoIn(ctx, Job::FisherRest, 118);                        // 0xb8
    case Job::FisherStore:  // 0xb7: the fish onto the pile
        StoreProduct(ctx, Good::Fish);
        NextStep(ctx, Job::FisherGoInAgain, 205);
        ctx.settler.slot = 0;
        return JobResult::Next;
    case Job::FisherRest: return RestartNow(ctx, Job::FisherSearch);  // 0xb9
    default: return JobResult::Next;                                  // not a job of this family (kJobFamily)
    }
}

// ------------------------------------------------------------- waterworker

// Job 0x7c: look for a tile of terrain class 0x60 in the building's area, then walk there.
JobResult WaterworkerSearch(SettlerContext& ctx) {
    CGameData* world = ctx.world;
    if (!WantsWork(ctx)) {
        return WaitTen(ctx);
    }
    if (!OutputHasRoom(ctx)) {
        return WaitTen(ctx);
    }
    bool found = false;
    std::uint32_t k = 0;
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    for (; k < kSearchSteps; ++k) {
        const Building& building = ctx.Workplace();
        const layout::MapOffset& offset = SearchOffset(world, ctx.settler, k);
        x = building.work_x + static_cast<std::uint32_t>(offset.dx);
        y = building.work_y + static_cast<std::uint32_t>(offset.dy);
        const std::uint32_t last = world->map_size - 1;
        if (x < 1 || x >= last || y < 1 || y >= last) {
            continue;
        }
        if ((TileAt(world, x, y).terrain & kTerrainClassMask) == kTerrainClassStream &&
            SameAreaAsDoor(world, building, x, y)) {
            found = true;
            break;
        }
    }
    AdvanceSearch(ctx, k, 800);
    if (!found) {
        return WaitTen(ctx);
    }
    OccupyTile(ctx);
    ctx.SetTarget(x, y);
    return NextStep(ctx, Job::WaterworkerLeave, 187);
}

JobResult RunWaterworker(SettlerContext& ctx, Job job) {
    switch (job) {
    case Job::WaterworkerGoIn: return StartSearching(ctx, Job::WaterworkerSearch);  // 0x73
    case Job::WaterworkerSearch: return WaterworkerSearch(ctx);
    case Job::WaterworkerLeave:  // 0xba: walk out
        ctx.world->MoveSettlerToBuildingTileB(ctx.number);
        ctx.settler.counter = 0;
        ctx.settler.job = Job::WaterworkerWalkToWater;
        return JobResult::Again;
    case Job::WaterworkerDraw:  // 0xbd: draw water, if still there
        if ((ctx.OwnTile().terrain & kTerrainClassMask) != kTerrainClassStream) {
            return WalkHome(ctx, Job::WaterworkerWalkHome);
        }
        ctx.settler.slot = Value(Good::Water);
        ctx.Animate(188);
        ctx.settler.job = Job::WaterworkerDrawn;
        return JobResult::Next;
    case Job::WaterworkerDrawn: return WalkHome(ctx, Job::WaterworkerWalkHome);                              // 0xbe
    case Job::WaterworkerHome: return ComeHome(ctx, Job::WaterworkerStore, 189, Job::WaterworkerRest, 124);  // 0xbf
    case Job::WaterworkerGoInAgain: return GoIn(ctx, Job::WaterworkerRest, 124);                             // 0xc1
    case Job::WaterworkerStore:  // 0xc0: the water onto the pile
        StoreProduct(ctx, Good::Water);
        NextStep(ctx, Job::WaterworkerGoInAgain, 190);
        ctx.settler.slot = 0;
        return JobResult::Next;
    case Job::WaterworkerRest: return RestartNow(ctx, Job::WaterworkerSearch);  // 0xc2
    default: return JobResult::Next;                                            // not a job of this family (kJobFamily)
    }
}

}  // namespace

// The food chain's workers (and the weapon smith, whose code sits among them): one step of their current job.
JobResult RunFoodJobs(SettlerContext& ctx) {
    const auto job = static_cast<Job>(ctx.job);
    switch (job) {
    case Job::WeaponSmithGoIn:
    case Job::WeaponSmithTakeInputs:
    case Job::WeaponSmithTakeCoal:
    case Job::WeaponSmithWork:
    case Job::WeaponSmithTakeIron:
    case Job::WeaponSmithFinish:
    case Job::WeaponSmithEndRound:
    case Job::WeaponSmithTakeCoalAgain: return RunWeaponSmith(ctx, job);
    case Job::PigFarmGoIn:
    case Job::PigFarmTakeInputs:
    case Job::PigFarmTakeGrain:
    case Job::PigFarmTakeWater:
    case Job::PigFarmFed:
    case Job::PigFarmTakeOut:
    case Job::PigFarmStorePig:
    case Job::PigFarmEndRound:
    case Job::DonkeyFarmGoIn:
    case Job::DonkeyFarmTakeInputs:
    case Job::DonkeyFarmTakeGrain:
    case Job::DonkeyFarmTakeWater:
    case Job::DonkeyFarmFed:
    case Job::DonkeyFarmTakeOut:
    case Job::DonkeyFarmRelease:
    case Job::DonkeyFarmEndRound: return RunAnimalFarms(ctx, job);
    case Job::ButcherGoIn:
    case Job::ButcherTakeInputs:
    case Job::ButcherTakePig:
    case Job::ButcherWork:
    case Job::ButcherStoreMeat:
    case Job::ButcherEndRound:
    case Job::ButcherTakePigAgain:
    case Job::MillerGoIn:
    case Job::MillerTakeInputs:
    case Job::MillerGrind:
    case Job::MillerWork:
    case Job::MillerStoreFlour:
    case Job::MillerEndRound:
    case Job::MillerGrindAgain:
    case Job::BakerGoIn:
    case Job::BakerTakeInputs:
    case Job::BakerTakeWater:
    case Job::BakerTakeFlour:
    case Job::BakerWork:
    case Job::BakerStoreBread:
    case Job::BakerEndRound:
    case Job::BakerTakeWaterAgain: return RunMills(ctx, job);
    case Job::FarmerGoIn:
    case Job::FarmerSearch:
    case Job::FarmerLeaveToSow:
    case Job::FarmerSow:
    case Job::FarmerSown:
    case Job::FarmerBackIn:
    case Job::FarmerLeaveToHarvest:
    case Job::FarmerAtField:
    case Job::FarmerHarvest:
    case Job::FarmerHome:
    case Job::FarmerStore:
    case Job::FarmerGoInAgain:
    case Job::FarmerRest: return RunFarmer(ctx, job);
    case Job::FisherGoIn:
    case Job::FisherSearch:
    case Job::FisherLeave:
    case Job::FisherCast:
    case Job::FisherCastDone:
    case Job::FisherHome:
    case Job::FisherStore:
    case Job::FisherGoInAgain:
    case Job::FisherRest: return RunFisher(ctx, job);
    case Job::WaterworkerGoIn:
    case Job::WaterworkerSearch:
    case Job::WaterworkerLeave:
    case Job::WaterworkerDraw:
    case Job::WaterworkerDrawn:
    case Job::WaterworkerHome:
    case Job::WaterworkerStore:
    case Job::WaterworkerGoInAgain:
    case Job::WaterworkerRest: return RunWaterworker(ctx, job);
    default: return JobResult::Next;  // not a job of this family (kJobFamily)
    }
}

}  // namespace s3re::game::settler_jobs

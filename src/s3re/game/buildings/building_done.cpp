// A construction site becomes a finished building.
//
// CGameData::BuildingDone (0x004dbc50): (building) thiscall, ret 4. Called
// by UpdateSettlers (the builder's job 0x12 when the last stage is done),
// the map loader 0x4fd540 (buildings placed by the map) and 0x506cf0. EAX
// not used by the callers. In order:
//   1. QueuePendingEvent(1, building, 0). buildup +0x21 = 0, word +0x8 = 0,
//      work tile +0x30/+0x32 = position +0x2/+0x4, bytes +0x19, +0x1a,
//      +0x1b, +0x1c, +0x1e, +0x1f, +0x20 = 0, +0x18 = 1, word +0x38 = 100,
//      +0x34 = 0, word +0x28 = 0. race = the owner's race (player +0x4).
//      RemovePileFromTile(+0x10), RemovePileFromTile(+0x12) (the site's
//      material piles).
//   2. Military buildings 0xf / 0x10 / 0x12: +0x38 = the int16 at S3.EXE
//      0x659664 / 0x659668 / 0x65966c (250 / 500 / 1000, hit points?),
//      +0x1a = 1, +0x1c = 0, +0x20 = 0; a soldier tile (x, y) by type and
//      race (0xf: (2,1) (2,1) (0,1) (2,1); 0x10: (-1,2) (-1,2) (0,1) (0,2);
//      0x12: (-1,3) (1,6) (0,3) (0,4) from the position); for a race above
//      3 x and y are the building number (the original reads its argument
//      slot, which the other paths overwrite). UnblockTile(x, y), settler =
//      CreateSettler(x, y, 0x25, owner) with job 0xad and building +0x22 =
//      the building, and building +0x22 = settler.
//   3. Per type (each tested in this order; "door" = +0xa/+0xc, "pile g" =
//      CreatePile(door, g, 0, 0xff) stored in +0xe, "work" = work tile =
//      (+0xe, +0x14) before that): 3 work, pile 2; 2 work, pile 3; 5 work;
//      4 pile 1; 7 pile 5; 8 pile 6; 9 pile 7; 0x25 pile 0x1c; 0x1d/0x38
//      pile 0x19; 0xa pile 0xa; 0xb pile [0x730ef0] (11); 0xc piles
//      (not stored) 0xd at the door, 0xc (-1,0), 0xe (+1,0), 0xf (-1,-1),
//      0x10 (+1,+1), 0x11 (0,-1), 0x20 (0,+1) from the door; 0xd piles 0x12
//      door, 0x13 (-1,0), 0x14 (+1,0); 0x19 work, pile 8; 0x17 pile 0x17;
//      0x15 pile 0x18; 0x18 work, pile 9; 0x11 pile 0x16; 0x14 pile 4;
//      0x1e work, pile 0x1a; 0xe work, pile 0x15; 0x16 pile 0x21; 0x24 work,
//      pile 0x1b; 0x26 pile 0x1d; 0x27 pile 5; 0x28 pile 0x1e; 0x1f, 0x2f,
//      0x30, 0x32: +0x1a, +0x1b, +0x1c, +0x1f, +0x20 = 0; 0x20 the same and
//      +0x22 = 0xffff; 0x22: +0x1b = 0 and six piles CreatePile(position +
//      S3.EXE table 0x6594a4[race][k], 0xff, 0, 0xfc), each with prev +0xa
//      = the building, chained by next +0xc (the last 0), the first in
//      +0xe, then +0x34 = AllocBuildingExtra(owner); 0x21: +0x22 = 0xffff,
//      +0x1b = +0x20 = 0, the same with table 0x659564; 1: DebugLog
//      "BuildingDone: Storage.ProductionPile Good = %u" (+0xe), then six
//      CreatePile(position + (-2,0) (2,0) (-2,-2) (2,2) (0,-2) (0,2), +0xe,
//      0, 0); 0x1a/0x1b/0x1c: +0x19 = byte [0x730f00] (10) * 1/3/10 (low
//      byte); 0x2e, 0x2c, 0x2a, 0x36: +0x1c = 0; 0x2d, 0x2b, 0x29, 0x37:
//      +0x1c = 1, +0x19 = 1, and unless bit 0 of player +0x8 is set: player
//      +0x8c (mana) += 8, +0x90 += 8 and the S3.EXE dword 0x7acfe0[owner *
//      17] += 8 (temples, probably); 0x33 work, pile 0x23; 0x34 pile 0x22;
//      0x35 piles (not stored) 0xb at door (-1,0), 0xa at (+1,0).
//   4. +0x10, +0x12, +0x14 = 0; for k = 0..2: good = S3.EXE 0x6a6824[type
//      * 3 + k]; if not 0: DebugLog "%u. Warenstapel an Gebaude gefunden!
//      Typ = %u" (k + 1, good), pile = CreatePile(position + table
//      0x6a6ad0[(race * 57 + type) * 3 + k], good, 0, 0xfd) (race read from
//      the player again) into +0x10 + 2k, DebugLog "AddBuilding: y = %u - OP1
//      = %u - OP2 = %u - OP3 = %u" (pile, +0x10, +0x12, +0x14).
// Coordinates are computed in 32 bits (word + offset) as in the original.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/races.h"
#include "game/enums/settler_types.h"
#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/piles.h"
#include "game/enums/job_ids.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

std::uint32_t __fastcall CGameData_AllocBuildingExtra(CGameData* world, void* edx, std::uint32_t value);

namespace {

using layout::Building;
using layout::Player;

using B = BuildingType;
using G = Good;

// The trade piles of a harbour or marketplace.
constexpr std::uint32_t kStorePiles = 6;
constexpr std::uint16_t kNoDirection = 0xffff;  // Building::dock_direction not chosen yet

// The settler a finished military building gets (type 37 = 0x25, a placeholder; its job is
// SettlerJob::GuardHeal; Building::guard keeps it).
constexpr SettlerType kGuardType = SettlerType::Type37;

constexpr std::uint16_t kStartHitPoints = 100;
constexpr std::int32_t kTempleMana = 8;
constexpr std::int32_t kPlayerFlagNoTempleMana = 1;  // Player::flags bit 0

// The pending event BuildingDone queues first (QueuePendingEvent(1, building, 0)).
constexpr std::uint32_t kEventBuildingDone = 1;

// UnblockTile (verified, area_split.cpp) through its S3.EXE address, so that
// tests can replace its region floods by a recording stub.
constexpr std::uintptr_t kUnblockTile = 0x0051b770;

std::uint32_t PileAt(CGameData* world, std::uint32_t x, std::uint32_t y, std::uint32_t good, PileKind kind) {
    return CGameData_CreatePile(world, nullptr, x, y, good, 0, Value(kind));
}

std::uint32_t PileAt(CGameData* world, std::uint32_t x, std::uint32_t y, Good good, PileKind kind) {
    return PileAt(world, x, y, static_cast<std::uint32_t>(Value(good)), kind);
}

// The output pile at the door (stored in +0xe by the callers).
std::uint16_t DoorPile(CGameData* world, const Building& building, std::uint32_t good) {
    return static_cast<std::uint16_t>(PileAt(world, building.door_x, building.door_y, good, PileKind::Output));
}

std::uint16_t DoorPile(CGameData* world, const Building& building, Good good) {
    return DoorPile(world, building, static_cast<std::uint32_t>(Value(good)));
}

// An output pile next to the door, not stored in the building.
void PileNextToDoor(CGameData* world, const Building& building, std::int32_t dx, std::int32_t dy, Good good) {
    PileAt(world, building.door_x + static_cast<std::uint32_t>(dx), building.door_y + static_cast<std::uint32_t>(dy),
           good, PileKind::Output);
}

// The work tile becomes the position kept in +0xe/+0x14 during construction.
void WorkFromSite(Building& building) {
    building.work_x = building.pile_ring;
    building.work_y = building.piles[2];
}

// Step 1 (after the pending event): the construction state is reset.
void ResetSite(Building& building) {
    building.buildup = 0;
    building.worker = 0;
    building.work_x = building.x;
    building.work_y = building.y;
    building.site.boards_missing = 0;
    building.site.stones_missing = 0;
    building.site.diggers = 0;
    building.site.builders = 0;
    building.site.builders_at_work = 0;  // +0x1d (diggers_at_work) stays
    building.site.materials_total = 0;
    building.site.materials_used = 0;
    building.request_flags = 1;
    building.hit_points = kStartHitPoints;
    building.trade = 0;
    building.input_amount[2] = 0;
}

// Step 2: towers and castle get their hit points and their guard settler on a tile that depends on type
// and race. For a race above 3 the original reads its argument slot (overwritten by the building number by
// then) as both coordinates; ours uses the building number on purpose.
void FinishMilitaryBuilding(CGameData* world, std::uint32_t buildingId, Building& building, std::uint32_t kind) {
    building.hit_points = static_cast<std::uint16_t>(g_militaryHitPoints[kind]);
    building.military.class1_wanted = 1;
    building.military.class2_wanted = 0;
    building.military.class3_wanted = 0;
    // Guard tile offsets per kind (small tower, large tower, castle) and race (Roman, Egyptian, Asian, Amazon).
    static constexpr std::int32_t kGuardTile[3][kRaces][2] = {
        {{2, 1}, {2, 1}, {0, 1}, {2, 1}},
        {{-1, 2}, {-1, 2}, {0, 1}, {0, 2}},
        {{-1, 3}, {1, 6}, {0, 3}, {0, 4}},
    };
    const std::int32_t race = Value(world->players[building.owner].race);
    std::uint32_t x = buildingId;
    std::uint32_t y = buildingId;
    if (race >= 0 && race < kRaces) {
        x = building.x + static_cast<std::uint32_t>(kGuardTile[kind][race][0]);
        y = building.y + static_cast<std::uint32_t>(kGuardTile[kind][race][1]);
    }
    world->UnblockTile(x, y);
    const std::uint32_t guard = CGameData_CreateSettler(world, nullptr, x, y, Value(kGuardType), building.owner);
    world->settlers[guard].job = SettlerJob::GuardHeal;
    world->settlers[guard].building = static_cast<std::uint16_t>(buildingId);
    building.guard = static_cast<std::uint16_t>(guard);
}

// Six store piles around the building (harbour and marketplace), linked to it.
void CreateStorePiles(CGameData* world, std::uint32_t buildingId, const std::int32_t* offsets) {
    Building& building = world->buildings[buildingId];
    std::uint32_t previous = 0;
    for (std::uint32_t k = 0; k < kStorePiles; ++k) {
        const std::uint32_t pile =
            PileAt(world, building.x + static_cast<std::uint32_t>(offsets[2 * k]),
                   building.y + static_cast<std::uint32_t>(offsets[2 * k + 1]), Good::Empty, PileKind::TradeRing);
        world->piles[pile].prev = static_cast<std::uint16_t>(buildingId);
        if (k == 0) {
            building.pile_ring = static_cast<std::uint16_t>(pile);
        } else {
            world->piles[previous].next = static_cast<std::uint16_t>(pile);
        }
        if (k == kStorePiles - 1) {
            world->piles[pile].next = 0;
        }
        previous = pile;
    }
    building.trade = static_cast<std::uint16_t>(CGameData_AllocBuildingExtra(world, nullptr, building.owner));
}

// A large temple adds mana unless the player's flag bit 0 is set.
void FinishLargeTemple(CGameData* world, Building& building) {
    building.temple.countdown = 1;
    building.temple.points = 1;
    Player& player = world->players[building.owner];
    if ((player.flags & kPlayerFlagNoTempleMana) != 0) {
        return;
    }
    player.mana += kTempleMana;
    world->players[building.owner].mana_total += kTempleMana;
    g_playerInfo[building.owner].stats.offerings += kTempleMana;
}

// The war machine workshops and the large gong (BuildingWorkshopBytes, bytes +0x1a..+0x20).
void ClearWorkshopBytes(Building& building) {
    building.workshop.wanted[0] = 0;
    building.workshop.wanted[1] = 0;
    building.workshop.wanted[2] = 0;
    building.workshop.state = 0;
    building.workshop.extra_tiles = 0;
}

// Step 3: the type's own piles and fields. The original tests the types one after another; each type
// matches exactly one test and nothing in between changes the type, so a switch does the same.
void FinishByType(CGameData* world, std::uint32_t buildingId, Building& building, std::int32_t race) {
    switch (building.art) {
    // Producers whose work tile is the position kept during construction.
    case B::Stonecutter: WorkFromSite(building); building.pile_ring = DoorPile(world, building, G::Stone); break;
    case B::Woodcutter: WorkFromSite(building); building.pile_ring = DoorPile(world, building, G::Log); break;
    case B::Forester: WorkFromSite(building); break;
    case B::Fishery: WorkFromSite(building); building.pile_ring = DoorPile(world, building, G::Fish); break;
    case B::Farm: WorkFromSite(building); building.pile_ring = DoorPile(world, building, G::Grain); break;
    case B::Waterworks: WorkFromSite(building); building.pile_ring = DoorPile(world, building, G::Water); break;
    case B::Vineyard: WorkFromSite(building); building.pile_ring = DoorPile(world, building, G::Wine); break;
    case B::RiceFarm: WorkFromSite(building); building.pile_ring = DoorPile(world, building, G::Rice); break;
    case B::Apiary: WorkFromSite(building); building.pile_ring = DoorPile(world, building, G::Honey); break;

    // One output pile at the door.
    case B::Sawmill: building.pile_ring = DoorPile(world, building, G::Board); break;
    case B::CoalMine: building.pile_ring = DoorPile(world, building, G::Coal); break;
    case B::GoldMine: building.pile_ring = DoorPile(world, building, G::GoldOre); break;
    case B::IronMine: building.pile_ring = DoorPile(world, building, G::IronOre); break;
    case B::GemMine: building.pile_ring = DoorPile(world, building, G::Gems); break;
    case B::SulfurMine:
    case B::AmazonSulfurMine: building.pile_ring = DoorPile(world, building, G::Sulfur); break;
    case B::GoldSmelter: building.pile_ring = DoorPile(world, building, G::Gold); break;
    // The iron smelter's good comes from a global (S3.EXE 0x730ef0, 11 = iron).
    case B::IronSmelter:
        building.pile_ring = DoorPile(world, building, g_ruleNumbers.get().smelter_good);
        break;
    case B::PigFarm: building.pile_ring = DoorPile(world, building, G::Pig); break;
    case B::Slaughterhouse: building.pile_ring = DoorPile(world, building, G::Meat); break;
    case B::Mill: building.pile_ring = DoorPile(world, building, G::Flour); break;
    case B::Bakery: building.pile_ring = DoorPile(world, building, G::Bread); break;
    case B::Distillery: building.pile_ring = DoorPile(world, building, G::RiceLiquor); break;
    case B::Brewery: building.pile_ring = DoorPile(world, building, G::Beer); break;
    case B::CharcoalBurner: building.pile_ring = DoorPile(world, building, G::Coal); break;
    case B::PowderMaker: building.pile_ring = DoorPile(world, building, G::Gunpowder); break;
    case B::Meadery: building.pile_ring = DoorPile(world, building, G::Mead); break;

    // Several output piles around the door, not stored in the building.
    case B::Toolsmith:
        PileNextToDoor(world, building, 0, 0, G::Hammer);
        PileNextToDoor(world, building, -1, 0, G::Shovel);
        PileNextToDoor(world, building, 1, 0, G::Axe);
        PileNextToDoor(world, building, -1, -1, G::Pickaxe);
        PileNextToDoor(world, building, 1, 1, G::Saw);
        PileNextToDoor(world, building, 0, -1, G::FishingRod);
        PileNextToDoor(world, building, 0, 1, G::Scythe);
        break;
    case B::Weaponsmith:
        PileNextToDoor(world, building, 0, 0, G::Sword);
        PileNextToDoor(world, building, -1, 0, G::Bow);
        PileNextToDoor(world, building, 1, 0, G::Spear);
        break;
    case B::Laboratory:
        PileNextToDoor(world, building, -1, 0, G::Iron);
        PileNextToDoor(world, building, 1, 0, G::Gold);
        break;

    case B::CatapultWorkshop:
    case B::BallistaWorkshop:
    case B::CannonWorkshop:
    case B::LargeGong: ClearWorkshopBytes(building); break;
    case B::Shipyard:
        ClearWorkshopBytes(building);
        building.dock_direction = kNoDirection;
        break;

    // Trade buildings: a ring of six store piles from the race's table (S3.EXE 0x6594a4, 0x659564).
    case B::Marketplace:
        building.trading.goods_cursor = 0;
        CreateStorePiles(world, buildingId,
                         &g_storePileOffsets22[0][0][0] + static_cast<std::uint32_t>(race) * kStorePiles * 2);
        break;
    case B::Harbour:
        building.dock_direction = kNoDirection;
        building.trading.goods_cursor = 0;
        building.trading.call_countdown = 0;
        CreateStorePiles(world, buildingId,
                         &g_storePileOffsets21[0][0][0] + static_cast<std::uint32_t>(race) * kStorePiles * 2);
        break;

    // The storehouse: six piles of its production good around it.
    case B::Storehouse: {
        GameDebugLog(texts::kBuildingDoneProductionPile, static_cast<std::uint32_t>(building.pile_ring));
        static constexpr std::int32_t kAround[kStorePiles][2] = {{-2, 0}, {2, 0}, {-2, -2}, {2, 2}, {0, -2}, {0, 2}};
        for (const auto& d : kAround) {
            PileAt(world, building.x + static_cast<std::uint32_t>(d[0]), building.y + static_cast<std::uint32_t>(d[1]),
                   building.pile_ring, PileKind::Storehouse);
        }
        break;
    }

    // Residences: births = the global unit (S3.EXE 0x730f00, 10) times 1, 3 or 10, in a byte.
    case B::SmallResidence: building.residence.births = static_cast<std::uint8_t>(g_ruleNumbers.get().residence_unit); break;
    case B::MediumResidence: building.residence.births = static_cast<std::uint8_t>(g_ruleNumbers.get().residence_unit * 3); break;
    case B::LargeResidence: building.residence.births = static_cast<std::uint8_t>(g_ruleNumbers.get().residence_unit * 10); break;

    case B::SmallPagoda:
    case B::SmallTemple:
    case B::Sphinx:
    case B::AmazonSmallTemple: building.temple.countdown = 0; break;
    case B::LargePagoda:
    case B::LargeTemple:
    case B::Pyramid:
    case B::AmazonLargeTemple: FinishLargeTemple(world, building); break;

    default: break;
    }
}

// Step 4: the input piles from the type's table (S3.EXE 0x6a6824 goods, 0x6a6ad0 offsets per race and type).
void CreateInputPiles(CGameData* world, Building& building) {
    building.piles[0] = 0;
    building.piles[1] = 0;
    building.piles[2] = 0;
    for (std::uint32_t k = 0; k <= 2; ++k) {
        const std::int32_t good = g_buildingInputGoods[Value(building.art)][k];
        if (good == 0) {
            continue;
        }
        GameDebugLog(texts::kPileFoundAtBuilding, k + 1, static_cast<std::uint32_t>(good));
        // The race is read from the player again.
        const std::uint32_t race = static_cast<std::uint32_t>(world->players[building.owner].race);
        const std::uint32_t entry = (race * kBuildingTypeCount + Value(building.art)) * 3 + k;
        const std::int32_t* offset = g_buildingInputOffsets[entry];
        const std::uint32_t pile = PileAt(world, building.x + static_cast<std::uint32_t>(offset[0]),
                                          building.y + static_cast<std::uint32_t>(offset[1]),
                                          static_cast<std::uint32_t>(good), PileKind::Order);
        building.piles[k] = static_cast<std::uint16_t>(pile);
        GameDebugLog(texts::kAddBuilding, pile, static_cast<std::uint32_t>(building.piles[0]),
                     static_cast<std::uint32_t>(building.piles[1]), static_cast<std::uint32_t>(building.piles[2]));
    }
}

}  // namespace

void __fastcall CGameData_RemovePileFromTile(CGameData* world, void* edx, std::uint32_t pile);

// Purpose: Turns a finished construction site into a working building: resets
// its construction state, puts the garrison's first soldier into a military
// building, and creates the building's goods piles (output, input and
// storage piles, by type and race). CGameData::BuildingDone (0x4dbc50).
void __fastcall CGameData_BuildingDone(CGameData* world, void*, std::uint32_t buildingId) {
    CGameData_QueuePendingEvent(world, nullptr, kEventBuildingDone, buildingId, 0);
    Building& building = world->buildings[buildingId];
    ResetSite(building);
    const std::int32_t race = Value(world->players[building.owner].race);
    CGameData_RemovePileFromTile(world, nullptr, building.piles[0]);  // the site's material piles
    CGameData_RemovePileFromTile(world, nullptr, building.piles[1]);

    switch (building.art) {
    case B::SmallTower: FinishMilitaryBuilding(world, buildingId, building, 0); break;
    case B::LargeTower: FinishMilitaryBuilding(world, buildingId, building, 1); break;
    case B::Castle: FinishMilitaryBuilding(world, buildingId, building, 2); break;
    default: break;
    }
    FinishByType(world, buildingId, building, race);
    CreateInputPiles(world, building);
}

using BuildingDoneFn = decltype(&CGameData_BuildingDone);
S3RE_HOOK(0x004dbc50, CGameData_BuildingDone, BuildingDoneFn, Original_CGameData_BuildingDone, CGameData_BuildingDone);

}  // namespace s3re::game

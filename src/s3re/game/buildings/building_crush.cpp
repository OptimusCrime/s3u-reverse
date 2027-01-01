// Removing buildings and construction sites: CrushBuilding and what it uses.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/job_ids.h"
#include "game/enums/objects.h"
#include "game/enums/piles.h"
#include "game/enums/settler_types.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/typed_fields.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <utility>
#include <vector>

namespace s3re::game {

namespace {

using layout::Building;
using layout::PlayerSiteCache;
using layout::Tile;

using B = BuildingType;
using Job = SettlerJob;

constexpr std::uint32_t kLayoutTypes = kBuildingTypeCount;
constexpr std::uint32_t kMarkFootprint = 0x80000000;
constexpr std::uint32_t kMarkFootprintEnd = 0x80000001;
constexpr std::uint32_t kMarkBorder = 0x80000002;
constexpr std::uint32_t kMarkEnd = 0x80000003;

constexpr std::uint8_t kTileFootprint = 0x08;  // Tile::flags: part of a building
constexpr std::uint8_t kTileLevelling = 0x04;  // Tile::flags: being levelled
constexpr std::uint32_t kGrid = 31;
constexpr std::uint32_t kGridCentre = 15;
constexpr std::uint32_t kSlotsPerPlayer = 30;

Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) { return TileAtOffset(world, TileOffset(x, y)); }

const std::uint32_t* Layout(Race race, BuildingType type) {
    return g_buildingLayouts[Value(type) + Value(race) * kLayoutTypes];
}

bool IsOneOf(Job job, std::initializer_list<Job> jobs) {
    for (const Job candidate : jobs) {
        if (candidate == job) {
            return true;
        }
    }
    return false;
}

bool IsOneOf(BuildingType type, std::initializer_list<BuildingType> types) {
    for (const BuildingType candidate : types) {
        if (candidate == type) {
            return true;
        }
    }
    return false;
}

// Clears the footprint mark and a stake on one tile.
void ClearFootprintTile(CGameData* world, std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAt(world, x, y);
    tile.flags &= static_cast<std::uint8_t>(~kTileFootprint);
    if (tile.object == kObjectStake) {
        tile.object = 0;
    }
}

constexpr std::uint8_t kFree = 0xff;  // Settler::owner / Building::owner of an unused record
constexpr Good kGoodNone = Good::Empty;
constexpr std::uint8_t kLineEndTerrain = kTerrainShore;  // a building's line ends at the shore (0x30)
constexpr std::uint16_t kNoDirection = 0xffff;

// Carriers bringing goods to a building pile (jobs 76..79, 0x4c..0x4f).
bool IsDeliveringJob(Job job) {
    return IsOneOf(job, {Job::CarrierWalkToSourcePile, Job::CarrierAtSourcePile, Job::CarrierWalkToTargetPile,
                         Job::CarrierAtTargetPile});
}

// Settlers on their way to take goods from a pile (its position is their target).
bool IsFetchingJob(Job job) {
    return IsOneOf(job, {Job::CarrierWalkToPile, Job::CarrierAtPile, Job::CarrierPickUp, Job::CarrierWalkToSourcePile,
                         Job::CarrierAtSourcePile, Job::CarrierWalkToTool, Job::CarrierTakeTool});
}

// Resets every settler with an owner for which `match` is true.
template <typename Match>
void ResetSettlersWhere(CGameData* world, Match match) {
    for (std::uint32_t n = 1; n <= world->settler_high_water; ++n) {
        const layout::Settler& settler = world->settlers[n];
        if (settler.owner != kFree && match(settler)) {
            world->ResetSettlerToIdle(n);
        }
    }
}

// Resets the settlers about to fetch goods from the pile.
void ResetFetchers(CGameData* world, const layout::Pile& pile) {
    ResetSettlersWhere(world, [&](const layout::Settler& s) {
        return IsFetchingJob(s.job) && s.target_x == pile.x && s.target_y == pile.y;
    });
}

}  // namespace

// 0x51aae0: Takes a building (or construction site) off the map: clears its footprint marks and stakes, unblocks the tiles it
// stood on and, for a site still being levelled, the levelling marks and its slot in the site cache.
void CGameData::ClearBuildingFootprint(std::uint32_t number) {
    Building& building = buildings[number];
    const std::uint32_t x = building.x;
    const std::uint32_t y = building.y;
    TileAt(this, x, y).object = 0;
    const std::uint32_t* p = Layout(building.race, building.art);
    while (*p++ != kMarkFootprint) {
    }
    // The part of the footprint that was blocked: also unblocked.
    for (; *p != kMarkFootprintEnd; p += 2) {
        const std::uint32_t tx = x + p[0];
        const std::uint32_t ty = y + p[1];
        ClearFootprintTile(this, tx, ty);
        UnblockTile(tx, ty);
    }
    // The rest of the footprint and the border.
    ++p;
    while (*p != kMarkEnd) {
        if (*p == kMarkBorder) {
            ++p;
        }
        ClearFootprintTile(this, x + p[0], y + p[1]);
        p += 2;
    }
    if (building.buildup != 1) {  // only a site in its levelling stage
        return;
    }
    const auto cacheOfSite = [&]() -> PlayerSiteCache& {
        const std::uint32_t slot = building.owner * kSlotsPerPlayer + building.levelling_slot;
        return site_cache[slot / kSlotsPerPlayer][slot % kSlotsPerPlayer];
    };
    for (std::uint32_t i = 0; i < kGrid; ++i) {
        for (std::uint32_t j = 0; j < kGrid; ++j) {
            if (cacheOfSite().grid[j * kGrid + i] != 0) {
                TileAt(this, building.x + j - kGridCentre, building.y + i - kGridCentre).flags &=
                    static_cast<std::uint8_t>(~kTileLevelling);
            }
        }
    }
    cacheOfSite().valid = 0;
}

// 0x4dbb10: Blocks a tile for a building, removing its landscape object and sending a settler standing there to the
// nearest free tile.
void CGameData::BlockTileAndMoveSettler(std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAt(this, x, y);
    const std::uint32_t settler = tile.settler;
    if (settler != 0) {
        ResetSettlerToIdle(settler);
        tile.settler = 0;
        BlockTile(x, y);
        tile.object = 0;
        this->PlaceSettlerNear(settler, x, y);
    } else {
        BlockTile(x, y);
        tile.object = 0;
    }
}

// 0x4dbb90: Blocks the straight line of tiles a finished building keeps from its work tile in one direction down to the
// shore (probably a shipyard's slipway or a harbour's landing) and forgets the direction.
void CGameData::BlockBuildingLine(std::uint32_t number) {
    Building& building = buildings[number];
    if (building.buildup != 0 || building.dock_direction == kNoDirection) {
        return;
    }
    const std::uint32_t direction = building.dock_direction;
    std::uint32_t x = building.work_x;
    std::uint32_t y = building.work_y;
    while (TileAt(this, x, y).terrain != kLineEndTerrain) {
        BlockTileAndMoveSettler(x, y);
        x = NeighbourX(x, direction);
        y = NeighbourY(y, direction);
    }
    building.dock_direction = kNoDirection;
}

// 0x504a00: Gives up a building's input pile: carriers bringing goods to it and ships loading from it stop, and its
// goods are left on the ground.
void CGameData::DropInputPile(std::uint32_t number) {
    layout::Pile& pile = piles[number];
    if ((pile.leaving >> 4) != 0) {  // units coming, in the high nibble
        ResetSettlersWhere(this,
                           [&](const layout::Settler& s) { return s.building == number && IsDeliveringJob(s.job); });
    }
    DebugLog(texts::kCannotFindBringers);  // always
    if (pile.leaving != 0) {
        // Jobs 307/308 (0x133/0x134): donkeys fetching from this pile (DonkeyWalkToPile, DonkeyLoad).
        ResetSettlersWhere(this, [&](const layout::Settler& s) {
            return IsOneOf(s.job, {Job::DonkeyWalkToPile, Job::DonkeyLoad}) && s.target_x == pile.x &&
                   s.target_y == pile.y;
        });
    }
    const std::uint32_t x = pile.x;
    const std::uint32_t y = pile.y;
    const std::uint32_t good = Value(pile.good);
    const std::uint32_t amount = pile.amount;
    pile.art = PileKind::Dropped;
    pile.amount = 0;
    RemovePileFromTile(number);
    if (amount != 0) {
        CreatePile(x, y, good, amount, Value(PileKind::Dropped));
    }
}

// 0x504b70: Gives up a storage pile of a building: deliveries to it and fetches from it are cancelled and its goods are
// left on the ground.
void CGameData::DropStoragePile(std::uint32_t number) {
    layout::Pile& pile = piles[number];
    const std::uint32_t area = TileAt(this, pile.x, pile.y).area;
    std::uint32_t coming = pile.coming;
    if (coming != 0) {
        for (std::uint32_t n = 1; n <= settler_high_water; ++n) {
            const layout::Settler& settler = settlers[n];
            if (settler.owner != kFree && settler.building == number && IsDeliveringJob(settler.job)) {
                ResetSettlerToIdle(n);
                --coming;
            }
        }
        if (coming != 0) {
            DebugLog(texts::kCannotFindBringers);
        }
    }
    if (pile.leaving != 0) {
        ResetFetchers(this, pile);
    }
    const std::uint32_t amount = pile.amount;
    const std::uint32_t good = Value(pile.good);
    const std::uint32_t x = pile.x;
    const std::uint32_t y = pile.y;
    for (std::uint32_t k = amount; k != 0; --k) {
        PileIncAmountLeaving(number);
        TakeGoodFromPile(number);
    }
    if (pile.good != kGoodNone) {
        DebugLog(texts::kPushingPileInEmptyList);
        MakePileEmpty(number);
    }
    // An empty pile record leaves its area's list of empty piles.
    if (pile.art == PileKind::Storehouse && pile.amount == 0 && pile.coming == 0) {
        if (pile.prev != 0) {
            piles[pile.prev].next = pile.next;
        } else {
            areas[area].pile_list = pile.next;
        }
        if (pile.next != 0) {
            piles[pile.next].prev = pile.prev;
        }
    }
    pile.art = PileKind::Dropped;
    RemovePileFromTile(number);
    if (amount != 0) {
        CreatePile(x, y, good, amount, Value(PileKind::Dropped));
    }
}

// 0x504e20: Gives up a building's output pile: settlers about to fetch from it stop, and its goods are left on the
// ground.
void CGameData::DropOutputPile(std::uint32_t number) {
    layout::Pile& pile = piles[number];
    if (pile.amount == 0) {
        RemovePileFromTile(number);
        return;
    }
    if (pile.leaving != 0) {
        ResetFetchers(this, pile);
    }
    const std::uint32_t x = pile.x;
    const std::uint32_t y = pile.y;
    const std::uint32_t good = Value(pile.good);
    const std::uint32_t amount = pile.amount;
    for (std::uint32_t k = amount; k != 0; --k) {
        PileIncAmountLeaving(number);
        TakeGoodFromPile(number);
    }
    RemovePileFromTile(number);
    CreatePile(x, y, good, amount, Value(PileKind::Dropped));
}

S3RE_METHOD(0x0051aae0, CGameData::ClearBuildingFootprint);
S3RE_METHOD(0x004dbb10, CGameData::BlockTileAndMoveSettler);
S3RE_METHOD(0x004dbb90, CGameData::BlockBuildingLine);
S3RE_METHOD(0x00504a00, CGameData::DropInputPile);
S3RE_METHOD(0x00504b70, CGameData::DropStoragePile);
S3RE_METHOD(0x00504e20, CGameData::DropOutputPile);

// --- RemoveBuildingGoods ----------------------------------------------------

namespace {

constexpr std::uint32_t kGoodBoards = Value(Good::Board);  // the construction materials
constexpr std::uint32_t kGoodStones = Value(Good::Stone);
constexpr std::uint32_t kDropPortion = 8;  // DropGoodNear takes at most a full pile
constexpr std::uint32_t kInputPiles = 3;   // Building::piles
constexpr std::uint32_t kStorePiles = 6;   // around a harbour or marketplace

// The pile number on the tile `dx`/`dy` from (x, y) (32-bit tile arithmetic).
std::uint32_t PileOn(CGameData* world, std::uint32_t x, std::uint32_t y, std::int32_t dx, std::int32_t dy) {
    return TileAt(world, x + static_cast<std::uint32_t>(dx), y + static_cast<std::uint32_t>(dy)).object_number;
}

// Settlers busy with the building's goods: carriers on their way with or for goods.
bool IsBuildingGoodsJob(Job job) {
    return IsOneOf(job, {Job::CarrierWalkToPile, Job::CarrierAtPile, Job::CarrierPickUp, Job::CarrierLeavePile,
                         Job::CarrierWalkToBuilding, Job::CarrierAtBuilding, Job::CarrierDeliver});
}

// The types with one output pile at the door (Building::pile_ring, created by BuildingDone).
bool HasOutputPile(BuildingType type) {
    return IsOneOf(type,
                   {B::Woodcutter,  B::Stonecutter, B::Sawmill,  B::CoalMine, B::GoldMine,       B::IronMine,
                    B::GoldSmelter, B::IronSmelter, B::Vineyard, B::Mill,     B::Bakery,         B::Slaughterhouse,
                    B::Distillery,  B::PigFarm,     B::Farm,     B::Fishery,  B::SulfurMine,     B::AmazonSulfurMine,
                    B::Waterworks,  B::RiceFarm,    B::GemMine,  B::Brewery,  B::CharcoalBurner, B::PowderMaker,
                    B::Apiary,      B::Meadery});
}

// Puts `amount` units of `good` near (x, y) in portions of at most 8.
void DropInPortions(CGameData* world, std::uint32_t good, std::uint32_t amount, std::uint32_t x, std::uint32_t y) {
    while (amount != 0) {
        if (amount <= kDropPortion) {
            world->DropGoodNear(good, amount, x, y);
            return;
        }
        world->DropGoodNear(good, kDropPortion, x, y);
        amount -= kDropPortion;
    }
}

// A finished building's piles are given up.
void DropFinishedBuildingPiles(CGameData* world, const Building& b) {
    if (b.piles[0] != 0) {
        world->RemovePileFromTile(b.piles[0]);
    }
    if (b.piles[1] != 0) {
        world->RemovePileFromTile(b.piles[1]);
    }
    if (b.piles[2] != 0) {
        world->RemovePileFromTile(b.piles[2]);
    }
    const BuildingType type = b.art;
    if (HasOutputPile(type)) {
        world->DropOutputPile(b.pile_ring);
    }
    // The smiths' and the laboratory's piles around the door (BuildingDone).
    if (type == B::Toolsmith) {
        static constexpr std::int32_t kTools[7][2] = {{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, 1}};
        for (const auto& d : kTools) {
            world->DropOutputPile(PileOn(world, b.door_x, b.door_y, d[0], d[1]));
        }
    }
    if (type == B::Weaponsmith) {
        static constexpr std::int32_t kWeapons[3][2] = {{0, 0}, {-1, 0}, {1, 0}};
        for (const auto& d : kWeapons) {
            world->DropOutputPile(PileOn(world, b.door_x, b.door_y, d[0], d[1]));
        }
    }
    if (type == B::Laboratory) {
        world->DropOutputPile(PileOn(world, b.door_x, b.door_y, 1, 0));
        world->DropOutputPile(PileOn(world, b.door_x, b.door_y, -1, 0));
    }
    if (type == B::Storehouse) {
        static constexpr std::int32_t kStores[kStorePiles][2] = {{2, 0}, {-2, 0}, {0, 2}, {0, -2}, {2, 2}, {-2, -2}};
        for (const auto& d : kStores) {
            world->DropStoragePile(PileOn(world, b.x, b.y, d[0], d[1]));
        }
    }
    // The ring of store piles of a marketplace or harbour (S3.EXE tables 0x6594a4, 0x659564, by race).
    for (const auto& store : {std::pair<B, const std::int32_t*>{B::Marketplace, &g_storePileOffsets22[0][0][0]},
                              std::pair<B, const std::int32_t*>{B::Harbour, &g_storePileOffsets21[0][0][0]}}) {
        if (type != store.first) {
            continue;
        }
        const std::int32_t* offsets = store.second + Value(b.race) * (kStorePiles * 2);
        for (std::uint32_t k = 0; k < kStorePiles; ++k) {
            world->DropInputPile(PileOn(world, b.x, b.y, offsets[2 * k], offsets[2 * k + 1]));
        }
    }
}

}  // namespace

// 0x4de430: Empties a building that is being removed (or a construction site): the goods in its piles go on the ground
// nearby, carriers and workers busy with them stop, its piles are given up, and half of its construction materials (of
// what was delivered, for a site) are left on the ground.
void CGameData::RemoveBuildingGoods(std::uint32_t number) {
    Building& b = buildings[number];
    // The input piles' goods go on the ground (the third only for a finished building).
    std::uint32_t coming = 0;
    for (std::uint32_t k = 0; k < kInputPiles; ++k) {
        if (b.piles[k] == 0 || (k == 2 && b.buildup != 0)) {
            continue;
        }
        const layout::Pile& pile = piles[b.piles[k]];
        coming += pile.coming;
        if (pile.amount == 0) {
            continue;
        }
        piles[b.piles[k]].leaving = 0;
        this->SubtractPlayerCounter(b.owner, Value(piles[b.piles[k]].good), piles[b.piles[k]].amount);
        DropGoodNear(Value(piles[b.piles[k]].good), piles[b.piles[k]].amount, b.x, b.y);
        piles[b.piles[k]].amount = 0;
    }
    DebugLog(texts::kGoodsOnTheirWay, coming);
    for (std::uint32_t n = 1; n <= settler_high_water; ++n) {
        const layout::Settler& settler = settlers[n];
        if (settler.owner != kFree && settler.building == number && IsBuildingGoodsJob(settler.job)) {
            ResetSettlerToIdle(n);
            --coming;
        }
    }
    DebugLog(texts::kResultAfterReduction, coming);

    if (b.buildup == 0) {
        DropFinishedBuildingPiles(this, b);
    } else {
        if (b.piles[0] != 0) {
            RemovePileFromTile(b.piles[0]);
        }
        if (b.piles[1] != 0) {
            RemovePileFromTile(b.piles[1]);
        }
    }
    RemoveBuildingFromAreaRequests(number);

    // Half of the construction materials (layout header word 1: boards in
    // bits 8..15, stones in bits 0..7); for a site only what was delivered
    // (the still missing amounts +0x19/+0x1a subtracted, 32-bit).
    const std::uint32_t materials = Layout(b.race, b.art)[1];
    std::uint32_t boards = (materials >> 8) & 0xff;
    std::uint32_t stones = materials & 0xff;
    if (b.buildup != 0) {
        boards -= b.site.boards_missing;
        stones -= b.site.stones_missing;
    }
    DropInPortions(this, kGoodBoards, boards / 2, b.x, b.y);
    DropInPortions(this, kGoodStones, stones / 2, b.x, b.y);
}

S3RE_METHOD(0x004de430, CGameData::RemoveBuildingGoods);

// --- The destruction cycle: CrushBuilding, DestroyBuildingAt, ReleaseSiteWorkers
// (RecalculateTerritory is in territory.cpp) ----------------------------------

namespace {

// The events CrushBuilding queues.
constexpr std::uint32_t kPendingEventCrushedAt = 3;    // QueuePendingEvent(3, x, y)
constexpr std::uint32_t kPendingEventCrushedType = 6;  // QueuePendingEvent(6, type, owner)
constexpr std::uint32_t kEventBuildingCrushed = 2;     // QueueEvent(2, building, type, owner)

// A garrisoned military building can't be crushed with an enemy soldier this close (offset table distance).
constexpr std::int32_t kEnemyProtectionDistance = 15;
constexpr std::int32_t kFirstSoldierClass = 1;  // classes 1..9 count as soldiers here
constexpr std::int32_t kLastSoldierClass = 9;

constexpr std::int32_t kProtectedMission = 70;  // g_campaignMission
constexpr std::uint32_t kSearchWarning = 9900;  // DestroyBuildingAt logs past this many offsets (0x26ac)

bool IsMilitary(BuildingType type) { return IsOneOf(type, {B::SmallTower, B::LargeTower, B::Castle}); }

// Positions of mission 70 whose buildings must not be crushed.
constexpr std::uint32_t kCampaign70Protected[17][2] = {
    {266, 533}, {276, 524}, {293, 512}, {312, 511}, {323, 510}, {342, 515}, {360, 528}, {377, 532}, {404, 555},
    {372, 544}, {365, 586}, {348, 594}, {326, 596}, {305, 591}, {297, 578}, {331, 570}, {429, 542},
};

// Types whose worker in +0x8 is sent away when the finished building goes.
bool HasWorker(BuildingType type) {
    return IsOneOf(type, {B::Woodcutter,
                          B::Stonecutter,
                          B::Sawmill,
                          B::Forester,
                          B::LookoutTower,
                          B::CoalMine,
                          B::IronMine,
                          B::GoldMine,
                          B::GoldSmelter,
                          B::IronSmelter,
                          B::Toolsmith,
                          B::Weaponsmith,
                          B::Vineyard,
                          B::Mill,
                          B::Bakery,
                          B::Slaughterhouse,
                          B::Distillery,
                          B::PigFarm,
                          B::Farm,
                          B::Fishery,
                          B::SulfurMine,
                          B::AmazonSulfurMine,
                          B::Waterworks,
                          B::CatapultWorkshop,
                          B::Hospital,
                          B::RiceFarm,
                          B::GemMine,
                          B::Brewery,
                          B::CharcoalBurner,
                          B::PowderMaker,
                          B::BallistaWorkshop,
                          B::CannonWorkshop,
                          B::DonkeyFarm,
                          B::Shipyard,
                          B::Apiary,
                          B::Meadery,
                          B::Laboratory,
                          B::LargeGong});
}

// Jobs of the construction workers and helpers bound to a building.
bool IsSiteWorker(const layout::Settler& s) {
    // A carrier fetching a shovel or hammer to become a digger or builder (tool_type = the type it becomes).
    const bool digOrBuild = s.tool_type == Value(SettlerType::Digger) || s.tool_type == Value(SettlerType::Builder);
    const bool diggerOrBuilder = s.art == SettlerType::Digger || s.art == SettlerType::Builder;
    switch (s.job) {
    case Job::CarrierWalkToTool:
    case Job::CarrierTakeTool: return digOrBuild;
    case Job::WalkToWork:
    case Job::ArriveAtWork: return diggerOrBuilder;
    case Job::DiggerDig:
    case Job::DiggerWalkToSpot:
    case Job::DiggerLevel:
    case Job::DiggerRaise:
    case Job::DiggerLower:
    case Job::BuilderStart:
    case Job::BuilderWalkToSpot:
    case Job::BuilderBuild:
    case Job::BuilderWalkToWait: return true;
    default: return false;
    }
}

}  // namespace

// 0x50e3b0: Sends away everybody working at or for a building that is being removed: diggers, builders and tool
// fetchers of a site, the worker of a finished building, and the garrison of a military building, whose territory is
// then recalculated without it.
void CGameData::ReleaseSiteWorkers(std::uint32_t number) {
    Building& b = buildings[number];
    // Only logged: the occupied digger and builder slots.
    constexpr std::uint32_t kSiteSlots = 8;
    for (std::uint32_t i = 0; i < kSiteSlots; ++i) {
        const std::uint8_t bit = static_cast<std::uint8_t>(1u << i);
        if ((b.digger_slots & bit) != 0) {
            DebugLog(texts::kDigger);
        }
        if ((b.builder_slots & bit) != 0) {
            DebugLog(texts::kBuilder);
        }
    }
    ResetSettlersWhere(this, [&](const layout::Settler& s) { return s.building == number && IsSiteWorker(s); });
    if (b.art == B::Barracks) {
        if (b.buildup != 0) {
            return;
        }
        // Carriers on their way to become recruits.
        ResetSettlersWhere(this, [&](const layout::Settler& s) {
            return s.building == number && s.job == Job::WalkToWork && s.art == SettlerType::Carrier;
        });
    }
    if (b.buildup != 0) {
        return;
    }
    if (b.worker != 0 && HasWorker(b.art)) {
        ResetSettlerToIdle(b.worker);
    }
    if (!IsMilitary(b.art)) {
        return;
    }
    // The garrison leaves (soldiers in job 140 sit in a slot of the building) and the territory is
    // recalculated without it.
    std::uint32_t soldier = b.garrison;
    if (soldier != 0) {
        while (soldier != 0) {
            if (settlers[soldier].job == Job::BowmanInTower) {
                LeaveBuildingSlot(soldier);
            }
            ResetSettlerToIdle(soldier);
            soldier = settlers[soldier].next;
        }
        b.garrison = 0;
        RecalculateTerritory(b.x, b.y);
    }
    // Non-civilians on their way to it.
    ResetSettlersWhere(this, [&](const layout::Settler& s) {
        return ClassOf(s) != SettlerClass::Civilian && s.building == number &&
               IsOneOf(s.job, {Job::WalkToWork, Job::ArriveAtWork, Job::SwordsmanEnterTower, Job::BowmanEnterTower,
                               Job::PikemanEnterTower});
    });
}

namespace {

// Whether a garrisoned military building is protected: while an enemy soldier stands within the protection distance.
bool EnemySoldierNear(CGameData* world, const Building& b, std::uint32_t protectedBuilding) {
    const layout::MapOffset* entry = world->offsets;
    do {
        if (protectedBuilding != 0) {
            return true;
        }
        const std::uint32_t tx = b.x + static_cast<std::uint32_t>(entry->dx);
        const std::uint32_t ty = b.y + static_cast<std::uint32_t>(entry->dy);
        if (world->IsOnMap(tx, ty) != 0) {
            const std::uint32_t settler = TileAt(world, tx, ty).settler;
            if (settler != 0) {
                const layout::Settler& s = world->settlers[settler];
                const std::int32_t theirs = (world->players + s.owner)->team;
                const std::int32_t ours = (world->players + b.owner)->team;
                const std::int32_t settlerClass = g_settlerTypeClass[Value(s.art)];
                if (theirs != ours && settlerClass >= kFirstSoldierClass && settlerClass <= kLastSoldierClass) {
                    protectedBuilding = 1;
                }
            }
        }
        ++entry;
    } while (entry->distance < kEnemyProtectionDistance);
    return protectedBuilding != 0;
}

}  // namespace

// 0x4d9250: Destroys a building (or construction site), unless it is a protected one: in mission 70 the listed positions, and
// a garrisoned military building with an enemy soldier within 14 steps. Logs the stages, queues the events for the UI and
// statistics, shows the destruction effect, and removes footprint, workers, goods and the building record. 1 if it was
// destroyed, 0 if protected.
bool CGameData::CrushBuilding(std::uint32_t number) {
    Building& b = buildings[number];
    DebugLog(texts::kStartCrushing, number, static_cast<std::uint32_t>(b.art));
    std::uint32_t protectedBuilding = 0;
    if (b.owner == kFree) {
        // (known difference: the original's result is uninitialized here)
        DebugLog(texts::kEndOfCrushing);
        return true;
    }
    if (g_campaignMission == kProtectedMission) {
        for (const auto& position : kCampaign70Protected) {
            if (b.x == position[0] && b.y == position[1]) {
                DebugLog(texts::kCampaign70NoCrush);
                protectedBuilding = 1;
            }
        }
    }
    if (b.buildup == 0 && IsMilitary(b.art) && b.garrison != 0 && offsets[0].distance < kEnemyProtectionDistance) {
        if (EnemySoldierNear(this, b, protectedBuilding)) {
            DebugLog(texts::kEndOfCrushing);
            return false;
        }
    }
    if (protectedBuilding != 0) {
        DebugLog(texts::kEndOfCrushing);
        return false;
    }
    if (b.buildup != 0) {
        this->ClearBuildingFlag02(number);
        this->ClearBuildingFlag04(number);
        this->ClearBuildingFlag10(number);
        this->ClearBuildingFlag08(number);
    }
    if (b.buildup == 0 && IsMilitary(b.art)) {
        // The guard settler (BuildingDone) disappears with the building.
        layout::Settler& guard = settlers[b.guard];
        guard.owner = kFree;
        TileAt(this, guard.x, guard.y).settler = 0;
    }
    QueuePendingEvent(kPendingEventCrushedAt, b.x, b.y);
    QueuePendingEvent(kPendingEventCrushedType, Value(b.art), b.owner);
    QueueEvent(kEventBuildingCrushed, number, Value(b.art), b.owner);
    layout::MapEffectTable* effects = &map_effects;
    {
        // The destruction effect.
        const std::uint32_t x = b.x;
        const std::uint32_t y = b.y;
        const std::uint32_t sy = this->TileScreenY(x, y);
        const std::uint32_t sx = this->TileScreenX(x, y);
        (effects)->Spawn_544f20(g_gameTick, sx, sy, x, y);
    }
    // The war machine workshops, the shipyard and the gong give back their extra tiles (state nibble 0x20
    // and up, extra_tiles set).
    if (IsOneOf(b.art, {B::Shipyard, B::CatapultWorkshop, B::BallistaWorkshop, B::CannonWorkshop, B::LargeGong}) &&
        b.buildup == 0) {
        const std::uint8_t state = static_cast<std::uint8_t>(b.workshop.state & 0xf0);
        if (state != 0 && state != 0x10 && b.workshop.extra_tiles != 0xff) {  // noqa-style: production states
            ReleaseBuildingExtraTiles(number);
        }
    }
    if (IsOneOf(b.art, {B::Shipyard, B::Harbour}) && b.dock_direction != kNoDirection) {
        BlockBuildingLine(number);
    }
    {
        const std::uint32_t sy = this->TileScreenY(b.x, b.y);
        const std::uint32_t sx = this->TileScreenX(b.x, b.y);
        (effects)->RemoveMatching(0, number, sx, sy);
    }
    DebugLog(texts::kCrush1);
    ClearBuildingFootprint(number);
    DebugLog(texts::kCrush2);
    ReleaseSiteWorkers(number);
    DebugLog(texts::kCrush3);
    RemoveBuildingGoods(number);
    DebugLog(texts::kCrush4);
    RemoveBuildingFromTiles(number);
    DebugLog(texts::kCrush5);
    DebugLog(texts::kEndOfCrushing);
    return true;
}

// 0x4d97b0: Destroys the building standing on tile (x, y): searches outwards over the offset table for a building whose
// layout covers the tile and crushes it. Logs every step past 9900 entries and keeps searching.
void CGameData::DestroyBuildingAt(std::uint32_t x, std::uint32_t y) {
    std::uint32_t found = 0;
    std::uint32_t number = y;
    for (std::uint32_t k = 0; found == 0; ++k) {
        const layout::MapOffset& entry = *(offsets + k);
        const std::uint32_t tx = x + static_cast<std::uint32_t>(entry.dx);
        const std::uint32_t ty = y + static_cast<std::uint32_t>(entry.dy);
        if (this->IsOnMap(tx, ty) != 0 && (TileAt(this, tx, ty).flags & layout::kTileHasBuilding) != 0) {
            number = TileAt(this, tx, ty).object_number;
            const Building& b = buildings[number];
            // Whether (x, y) is one of its footprint or border tiles (the whole layout is scanned).
            const std::uint32_t* p = Layout(b.race, b.art);
            while (*p++ != kMarkFootprint) {
            }
            for (; *p != kMarkFootprintEnd; p += 2) {
                if (p[0] + tx == x && p[1] + ty == y) {
                    found = 1;
                }
            }
            ++p;
            while (*p != kMarkEnd) {
                if (*p == kMarkBorder) {
                    ++p;
                }
                if (p[0] + tx == x && p[1] + ty == y) {
                    found = 1;
                }
                p += 2;
            }
        }
        if (k + 1 >= kSearchWarning) {
            DebugLog(texts::kBuildingNotInRange, x, y);
        }
    }
    CrushBuilding(number);
}

S3RE_METHOD(0x0050e3b0, CGameData::ReleaseSiteWorkers);
S3RE_METHOD(0x004d9250, CGameData::CrushBuilding);
S3RE_METHOD(0x004d97b0, CGameData::DestroyBuildingAt);

}  // namespace s3re::game

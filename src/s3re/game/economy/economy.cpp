// Callees of CGameData::UpdateEconomy (0x4e05e0): population counts and
// helpers of the economy step.
//
// CGameData::RecountPlayerPopulation (0x005104c0): () thiscall, ret. For
//   each of the 20 players: population (+0xc4) = 0, population_limit
//   (+0xc8) = population_limit_base (+0xcc), carriers (+0xd0) = 0,
//   surplus_carriers (+0xd4) = 0. Then for settlers 1..high water (re-read
//   every step) with an owner (!= 0xff) whose type class (S3.EXE 0x658f64)
//   is 0 or 10..29 (signed: civilians, thieves, geologists, pioneers,
//   mages): players[owner].population += 1, and for carriers (type 0) also
//   carriers += 1. Then for buildings 1..high water with an owner and
//   buildup 0 (finished): the small, medium and large residences (types
//   26/27/28, 0x1a..0x1c) add 10/30/100 to the owner's population_limit.
//   Finally per player: if population != 0 and population > limit
//   (unsigned), surplus_carriers = carriers - (((limit << 16) / population)
//   * carriers >> 16) (all 32-bit unsigned, truncating), else 0. The owner
//   indexes the player records without a bound check, as in the original.
//   EAX: not used by the only caller (UpdateEconomy).
// CGameData::SetTowerSoldierAnimation (0x0050e200): (settler) thiscall,
//   ret 4. Animation kind 374 (0x176) + the soldier's place among the nine
//   soldier types (swordsmen, bowmen, pikemen, levels 1..3 each: types 5,
//   0x20, 0x23, 8, 0x1e, 0x21, 0xf, 0x1f, 0x22; any other type counts as
//   the first) + 9 if the settler's building (+0x22) is a large tower
//   (0x10), + 18 for a castle (0x12); + 27 / + 54 for the building's race
//   1 / 2 (Egyptian, Asian). Then SetSettlerAnimation(settler, kind); EAX =
//   its result (the one caller overwrites AL at once). Called by
//   UpdateEconomy when a soldier enters a military building.
// CGameData::RequestSettlerForBuilding (0x004dacd0): (building, type)
//   thiscall, ret 8; EAX = the settler sent, or 0 (25 call sites in
//   UpdateEconomy test it). Area = the area of the building's door tile
//   (+0xa/+0xc). 1) The nearest (TileDistance from the building's position
//   +0x2/+0x4, first of equals) settler in the area's idle list of `type`
//   (area +0x12a, linked by settler +0x10/+0x12) without flag 0x80 (+0x14)
//   is unlinked, SetSettlerTarget(door), job 3 (WalkToWork), counter 0,
//   building +0x22 = building. 2) Else, with civilians =
//   CountAreaSettlersOfClass0(area) and carriers =
//   CountAreaSettlersOfType(area, 0): if settings_extra[0] (area +0x23e, a
//   percentage) * civilians / 100 >= carriers, no carrier can be spared:
//   NotifyLocalPlayer(owner, 0xc, x, y) unless type is 1 or 2 (digger,
//   builder); return 0. Types 1 / 2 also need settings_extra[1] / [2] *
//   civilians / 100 > CountAreaSettlersOfType(area, type) and the tool 0xc
//   / 0xd (shovel, hammer). Other workers' tools: ToolForType below (types
//   3, 4, 6, 0xa, 0xb, 0xe, 0x10, 0x11, 0x13 need a tool; types 7, 9, 0xc,
//   0xd, 0x12, 0x14..0x1d, 0x26, 0x2d..0x2f none; any other type: return
//   0). Without a tool: the nearest carrier (area list 0, no flag 0x80) is
//   unlinked, building = it, SetSettlerTarget(door), job 3, counter 0, type
//   +0x1 = type. With a tool: the nearest pile in the area's list of that
//   good with amount != leaving (distance d; for kinds other than 0xff
//   2 * (d + 5 * amount) - 10 * (leaving + 1), 32-bit) is the source; none:
//   NotifyLocalPlayer(owner, 0x18..0x1e by tool 0xc..0x11/0x20) except tool
//   0xc for type 1 / 0xd for type 2; return 0. The carrier nearest to the
//   source (no flag 0x80): PileIncAmountLeaving(source), unlinked,
//   SetSettlerTarget(source), job 0x68 (CarrierWalkToTool), counter 0,
//   building = it, good +0x1a = tool, +0x18 = type.
// CGameData::DispatchPileCarrier (0x005052c0): (pile) thiscall, ret 4. Area
//   = the area of the pile's tile. Only if the area's settings5[good] (+0x21a)
//   is set and its idle carrier list has at least four settlers. Target: the
//   pile in the area's list of the good with kind <= 0x32 (storehouse
//   piles), the same good and amount + coming != 8 with the smallest
//   TileDistance + 70 - 10 * (amount + coming); then the piles of the area's
//   empty list (+0x8) at TileDistance * 3 + 70 (all 32-bit, first of
//   equals). The carrier nearest to the pile (the flag 0x80 is not checked
//   here): PileIncAmountLeaving(pile), PileIncAmountComing(target),
//   SetPileGood(target, good) if its good differs, carrier unlinked,
//   SetSettlerTarget(pile), job 0x4c (76), counter 0, building = target,
//   good = the pile's good. Callers UpdateEconomy and UpdateEnvironment; EAX
//   unused.

#include "game/enums/races.h"
#include "game/enums/settler_types.h"
#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/piles.h"
#include "game/enums/job_ids.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/typed_fields.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).

namespace {

using layout::Building;
using layout::Player;
using layout::Settler;

constexpr std::uint8_t kFree = 0xff;  // Settler::owner / Building::owner of a free record

// Room the residences add to their owner's population limit.
constexpr std::uint32_t kSmallResidenceRoom = 10;
constexpr std::uint32_t kMediumResidenceRoom = 30;
constexpr std::uint32_t kLargeResidenceRoom = 100;

// The player record of an owner byte (no bound check, like the original).
Player& PlayerOf(CGameData* world, std::uint8_t owner) {
    return *(world->players + owner);
}

// Civilians (class 0) and the special units of classes 10..29 (thieves,
// geologists, pioneers, mages) count towards the population; soldiers,
// donkeys, war machines and ships don't. Signed compare, as the original.
bool CountsAsPopulation(SettlerClass settlerClass) {
    const std::int32_t value = Value(settlerClass);
    return settlerClass == SettlerClass::Civilian || (value >= 10 && value <= 29);
}

}  // namespace

void __fastcall CGameData_SetSettlerAnimation(CGameData* world, void* edx, std::uint32_t settler,
                                                       std::uint32_t kind);

using SettlerFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t settler);

// Purpose: Recounts each player's population (civilians and carriers) and the
// housing limit from the finished residences, and how many carriers are
// beyond that limit.
void __fastcall CGameData_RecountPlayerPopulation(CGameData* world, void*) {
    for (Player& player : world->players) {
        player.population = 0;
        player.population_limit = player.population_limit_base;
        player.carriers = 0;
        player.surplus_carriers = 0;
    }
    for (std::uint32_t n = 1; n <= world->settler_high_water; ++n) {
        const Settler& settler = world->settlers[n];
        if (settler.owner == kFree || !CountsAsPopulation(ClassOf(settler))) {
            continue;
        }
        ++PlayerOf(world, settler.owner).population;
        if (settler.art == SettlerType::Carrier) {
            ++PlayerOf(world, settler.owner).carriers;
        }
    }
    for (std::uint32_t n = 1; n <= world->building_high_water; ++n) {
        const Building& building = world->buildings[n];
        if (building.owner == kFree || building.buildup != 0) {
            continue;
        }
        std::uint32_t& limit = PlayerOf(world, building.owner).population_limit;
        switch (building.art) {
        case BuildingType::SmallResidence: limit += kSmallResidenceRoom; break;
        case BuildingType::MediumResidence: limit += kMediumResidenceRoom; break;
        case BuildingType::LargeResidence: limit += kLargeResidenceRoom; break;
        default: break;
        }
    }
    for (Player& player : world->players) {
        const std::uint32_t population = player.population;
        if (population != 0 && population > player.population_limit) {
            // The limit's share of the population as a 16.16 fraction,
            // applied to the carriers (truncating, as the original).
            const std::uint32_t share = (player.population_limit << 16) / population;
            player.surplus_carriers = player.carriers - ((share * player.carriers) >> 16);
        } else {
            player.surplus_carriers = 0;
        }
    }
}

namespace {

// The soldiers' animations in military buildings: 374 (0x176) is the first,
// then 9 per building kind (small tower, large tower, castle) and 27 per
// race.
constexpr std::uint32_t kTowerSoldierAnimation = 374;
constexpr std::uint32_t kAnimationsPerBuilding = 9;
constexpr std::uint32_t kAnimationsPerRace = 27;

// A soldier's place among the nine soldier types (swordsmen, bowmen,
// pikemen, levels 1..3 each); other types count as the first.
std::uint32_t SoldierAnimationIndex(SettlerType type) {
    switch (type) {
    case SettlerType::Swordsman2: return 1;
    case SettlerType::Swordsman3: return 2;
    case SettlerType::Bowman1: return 3;
    case SettlerType::Bowman2: return 4;
    case SettlerType::Bowman3: return 5;
    case SettlerType::Pikeman1: return 6;
    case SettlerType::Pikeman2: return 7;
    case SettlerType::Pikeman3: return 8;
    default: return 0;  // Swordsman1
    }
}

}  // namespace

// Purpose: Gives a soldier who has just entered a military building the
// animation for his type, the building's type and the building's race.
void __fastcall CGameData_SetTowerSoldierAnimation(CGameData* world, void*, std::uint32_t settler) {
    const Settler& soldier = world->settlers[settler];
    std::uint32_t kind = kTowerSoldierAnimation + SoldierAnimationIndex(soldier.art);
    const Building& building = world->buildings[soldier.building];
    if (building.art == BuildingType::LargeTower) {
        kind += kAnimationsPerBuilding;
    }
    if (building.art == BuildingType::Castle) {
        kind += 2 * kAnimationsPerBuilding;
    }
    if (building.race == Race::Egyptian) {
        kind += kAnimationsPerRace;
    }
    if (building.race == Race::Asian) {
        kind += 2 * kAnimationsPerRace;
    }
    CGameData_SetSettlerAnimation(world, nullptr, settler, kind);
}

using RecountFn = decltype(&CGameData_RecountPlayerPopulation);
S3RE_HOOK(0x005104c0, CGameData_RecountPlayerPopulation, RecountFn, Original_CGameData_RecountPlayerPopulation,
          CGameData_RecountPlayerPopulation);
S3RE_HOOK(0x0050e200, CGameData_SetTowerSoldierAnimation, decltype(&CGameData_SetTowerSoldierAnimation), Original_CGameData_SetTowerSoldierAnimation,
          CGameData_SetTowerSoldierAnimation);

// ---------------------------------------------------------------------------
// Workers and carriers for buildings and piles
// ---------------------------------------------------------------------------

namespace {

using layout::Area;
using layout::Pile;

using Job = SettlerJob;

constexpr std::uint8_t kSettlerFlagSurplus = 0x80;  // Settler::flags: surplus carrier (job 1)
constexpr std::uint8_t kPileFull = 8;               // units a storehouse pile holds
constexpr std::uint32_t kMinIdleCarriers = 4;       // DispatchPileCarrier keeps at least this many idle
constexpr std::uint32_t kStoreDistanceBias = 70;    // 0x46: added to every storehouse pile's distance
constexpr std::uint32_t kPercent = 100;             // settings_extra are percentages of the civilians

// NotifyLocalPlayer's kinds (the table at S3.EXE 0x659dd0).
constexpr std::uint32_t kNoticeNoCarriers = 12;  // 0xc: no carrier can be spared for a worker

// NotifyLocalPlayer and SetPileGood (package B, verified), called through
// S3RE_CALL.

void Notify(CGameData* world, std::uint32_t player, std::uint32_t kind, std::uint32_t x, std::uint32_t y) {
    world->NotifyLocalPlayer(player, kind, x, y);
}

layout::Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

// The settler of the list starting at `head` nearest to (x, y) by
// TileDistance(x, y, settler), the first of equals; settlers with the
// surplus flag are skipped if `skipSurplus`. `x`/`y` are re-read per
// settler through the callbacks, as the original reads them from memory.
template <typename X, typename Y>
std::uint32_t NearestInList(CGameData* world, std::uint32_t head, bool skipSurplus, X x, Y y) {
    std::uint32_t best = 0xffffffffu;
    std::uint32_t found = 0;
    for (std::uint32_t n = head; n != 0; n = world->settlers[n].next) {
        const Settler& s = world->settlers[n];
        if (skipSurplus && (s.flags & kSettlerFlagSurplus) != 0) {
            continue;
        }
        const std::uint32_t d = TileDistance(x(), y(), s.x, s.y);
        if (d < best) {
            best = d;
            found = n;
        }
    }
    return found;
}

// Takes settler n out of the doubly linked list whose head is `head`.
void UnlinkSettler(CGameData* world, std::uint16_t& head, std::uint32_t n) {
    Settler& s = world->settlers[n];
    if (s.prev != 0) {
        world->settlers[s.prev].next = s.next;
    } else {
        head = s.next;
    }
    if (s.next != 0) {
        world->settlers[s.next].prev = s.prev;
    }
}

// The list head of settler type `type` in an area (no bound check).
std::uint16_t& TypeList(Area& area, std::uint32_t type) {
    return *(area.settlers_by_type + type);
}

bool IsDiggerOrBuilder(std::uint32_t type) {
    return type == Value(SettlerType::Digger) || type == Value(SettlerType::Builder);
}

// The goods type (a tool) a carrier must fetch to become a worker of `type`,
// kNoTool if he can be converted at once, or kCannot if the type can't be
// made this way. Diggers and builders are handled by the caller (shovel,
// hammer).
constexpr std::uint32_t kNoTool = Value(Good::Nothing);
constexpr std::uint32_t kCannot = 0xffffffffu;

std::uint32_t ToolForType(std::uint32_t type) {
    using S = SettlerType;
    using G = Good;
    switch (type) {
    case Value(S::Woodcutter): return Value(G::Axe);
    case Value(S::Stonecutter): return Value(G::Pickaxe);
    case Value(S::Sawmiller): return Value(G::Saw);
    case Value(S::Miner): return Value(G::Pickaxe);
    case Value(S::Smith): return Value(G::Hammer);
    case Value(S::Butcher): return Value(G::Axe);
    case Value(S::Farmer): return Value(G::Scythe);
    case Value(S::Fisher): return Value(G::FishingRod);
    case Value(S::ShipyardWorker): return Value(G::Hammer);
    case Value(S::Forester):
    case Value(S::Smelter):
    case Value(S::Miller):
    case Value(S::Baker):
    case Value(S::Waterworker):
    case Value(S::PigFarmer):
    case Value(S::Type20):
    case Value(S::Healer):
    case Value(S::Geologist):
    case Value(S::Thief):
    case Value(S::CharcoalBurner):
    case Value(S::Distiller):
    case Value(S::Brewer):
    case Value(S::PowderMaker):
    case Value(S::Winegrower):
    case Value(S::RiceFarmer):
    case Value(S::Beekeeper):
    case Value(S::MeadMaker):
    case Value(S::Alchemist): return kNoTool;
    default: return kCannot;
    }
}

// The notification sent when no pile of a tool is found (24..30, 0x18..0x1e).
std::uint32_t MissingToolNotification(std::uint32_t tool) {
    using G = Good;
    switch (tool) {
    case Value(G::Shovel): return 24;
    case Value(G::Hammer): return 25;
    case Value(G::Axe): return 26;
    case Value(G::Pickaxe): return 27;
    case Value(G::Saw): return 28;
    case Value(G::FishingRod): return 29;
    case Value(G::Scythe): return 30;
    default: return 0;
    }
}

}  // namespace

std::uint32_t __fastcall CGameData_CountAreaSettlersOfClass0(CGameData* world, void* edx, std::uint32_t area);
std::uint32_t __fastcall CGameData_CountAreaSettlersOfType(CGameData* world, void* edx, std::uint32_t area,
                                                           std::uint32_t type);
void __fastcall CGameData_PileIncAmountComing(CGameData* world, void* edx, std::uint32_t pile);

namespace {

// 0x4dacd0, step 2 with a tool: the nearest pile of the tool in the area that
// still has a unit not already taken. Piles other than output piles count
// with their fill and reservations. 0 if there is none.
std::uint32_t NearestToolPile(CGameData* world, const Area& area, const Building& building, std::uint32_t tool) {
    std::uint32_t best = 0xffffffffu;
    std::uint32_t source = 0;
    for (std::uint32_t q = *(area.piles_by_goods + tool); q != 0; q = world->piles[q].next) {
        const Pile& p = world->piles[q];
        if (p.amount == p.leaving) {
            continue;
        }
        std::uint32_t d = TileDistance(building.x, building.y, p.x, p.y);
        if (p.art != PileKind::Output) {
            d = 2 * (d + 5 * p.amount) - 10 * (static_cast<std::uint32_t>(p.leaving) + 1);
        }
        if (d < best) {
            best = d;
            source = q;
        }
    }
    return source;
}

}  // namespace

// Purpose: Finds a worker of a type for a building: the nearest idle one of
// that type in the building's economy area, else a carrier who becomes one
// (directly, or after fetching the tool the job needs), if enough carriers
// are left. Notifies the player when carriers or a tool are missing.
// Returns the settler, or 0.
std::uint32_t __fastcall CGameData_RequestSettlerForBuilding(CGameData* world, void*, std::uint32_t number,
                                                             std::uint32_t type) {
    Building& b = world->buildings[number];
    const std::uint32_t areaNumber = TileAt(world, b.door_x, b.door_y).area;
    Area& area = world->areas[areaNumber];
    auto bx = [&] { return static_cast<std::uint32_t>(b.x); };
    auto by = [&] { return static_cast<std::uint32_t>(b.y); };

    // 1) An idle settler of the type.
    std::uint16_t& idle = TypeList(area, type);
    const std::uint32_t worker = NearestInList(world, idle, true, bx, by);
    if (worker != 0) {
        Settler& s = world->settlers[worker];
        UnlinkSettler(world, idle, worker);
        CGameData_SetSettlerTarget(world, nullptr, worker, b.door_x, b.door_y);
        s.job = Job::WalkToWork;
        s.counter = 0;
        s.building = static_cast<std::uint16_t>(number);
        return worker;
    }

    // 2) A carrier becomes one, if the area can spare him.
    const std::uint32_t civilians = CGameData_CountAreaSettlersOfClass0(world, nullptr, areaNumber);
    const std::uint32_t carriers =
        CGameData_CountAreaSettlersOfType(world, nullptr, areaNumber, Value(SettlerType::Carrier));
    if (area.settings_extra[0] * civilians / kPercent >= carriers) {
        if (!IsDiggerOrBuilder(type)) {
            Notify(world, b.owner, kNoticeNoCarriers, b.x, b.y);
        }
        return 0;
    }
    std::uint32_t tool = kNoTool;
    if (IsDiggerOrBuilder(type)) {
        // Diggers and builders have their own share of the civilians.
        const std::uint32_t count = CGameData_CountAreaSettlersOfType(world, nullptr, areaNumber, type);
        if (area.settings_extra[type] * civilians / kPercent <= count) {
            return 0;
        }
        tool = type == Value(SettlerType::Digger) ? Value(Good::Shovel) : Value(Good::Hammer);
    } else {
        tool = ToolForType(type);
        if (tool == kCannot) {
            return 0;
        }
    }
    std::uint16_t& carrierList = area.settlers_by_type[Value(SettlerType::Carrier)];

    if (tool == kNoTool) {
        const std::uint32_t carrier = NearestInList(world, carrierList, true, bx, by);
        if (carrier == 0) {
            return 0;
        }
        Settler& s = world->settlers[carrier];
        UnlinkSettler(world, carrierList, carrier);
        s.building = static_cast<std::uint16_t>(number);
        CGameData_SetSettlerTarget(world, nullptr, carrier, b.door_x, b.door_y);
        s.job = Job::WalkToWork;
        s.counter = 0;
        s.art = Truncated<SettlerType>(type);
        return carrier;
    }

    // The carrier fetches the tool first.
    const std::uint32_t source = NearestToolPile(world, area, b, tool);
    if (source == 0) {
        // Diggers and builders without a shovel or hammer are not reported.
        if ((tool == Value(Good::Shovel) && type == Value(SettlerType::Digger)) ||
            (tool == Value(Good::Hammer) && type == Value(SettlerType::Builder))) {
            return 0;
        }
        const std::uint32_t kind = MissingToolNotification(tool);
        if (kind != 0) {
            Notify(world, b.owner, kind, b.x, b.y);
        }
        return 0;
    }
    const Pile& pile = world->piles[source];
    const std::uint32_t carrier =
        NearestInList(world, carrierList, true, [&] { return static_cast<std::uint32_t>(pile.x); },
                      [&] { return static_cast<std::uint32_t>(pile.y); });
    if (carrier == 0) {
        return 0;
    }
    CGameData_PileIncAmountLeaving(world, nullptr, source);
    Settler& s = world->settlers[carrier];
    UnlinkSettler(world, carrierList, carrier);
    CGameData_SetSettlerTarget(world, nullptr, carrier, pile.x, pile.y);
    s.job = Job::CarrierWalkToTool;
    s.counter = 0;
    s.building = static_cast<std::uint16_t>(number);
    s.good = Truncated<Good>(tool);
    s.tool_type = static_cast<std::uint8_t>(type);
    return carrier;
}

namespace {

// 0x5052c0: whether the area's idle carrier list has at least four settlers
// (the original counts up to four).
bool HasIdleCarriersToSpare(CGameData* world, std::uint32_t carrierList) {
    std::uint32_t idle = 0;
    for (std::uint32_t n = carrierList; n != 0 && idle != kMinIdleCarriers; n = world->settlers[n].next) {
        ++idle;
    }
    return idle == kMinIdleCarriers;
}

// 0x5052c0: where the pile's goods go: the nearest storehouse pile of the
// good with room (fuller ones count as farther), or an empty storehouse
// place (three times as far). 0 if there is none.
std::uint32_t StorehouseTarget(CGameData* world, const Area& area, const Pile& pile) {
    std::uint32_t best = 0xffffffffu;
    std::uint32_t target = 0;
    for (std::uint32_t q = *(area.piles_by_goods + Value(pile.good)); q != 0; q = world->piles[q].next) {
        const Pile& p = world->piles[q];
        if (Value(p.art) > kLastStoragePileKind || Value(p.good) != Value(pile.good)) {
            continue;
        }
        const std::uint32_t filled = static_cast<std::uint32_t>(p.amount) + p.coming;
        if (filled == kPileFull) {
            continue;
        }
        const std::uint32_t d = TileDistance(pile.x, pile.y, p.x, p.y) + kStoreDistanceBias - filled * 10;
        if (d < best) {
            best = d;
            target = q;
        }
    }
    for (std::uint32_t q = area.pile_list; q != 0; q = world->piles[q].next) {
        const Pile& p = world->piles[q];
        const std::uint32_t d = TileDistance(pile.x, pile.y, p.x, p.y) * 3 + kStoreDistanceBias;
        if (d < best) {
            best = d;
            target = q;
        }
    }
    return target;
}

}  // namespace

// Purpose: Sends the nearest idle carrier of the area to a pile whose goods
// are to be stored, choosing their destination: the nearest storehouse pile
// of that good with room (fuller ones count as farther), or an empty
// storehouse place (counted three times as far). Only if the area's setting
// for that good allows it and at least four carriers are idle.
void __fastcall CGameData_DispatchPileCarrier(CGameData* world, void*, std::uint32_t number) {
    Pile& pile = world->piles[number];
    const std::uint32_t areaNumber = TileAt(world, pile.x, pile.y).area;
    Area& area = world->areas[areaNumber];
    if (*(area.settings5 + Value(pile.good)) == 0) {
        return;
    }
    std::uint16_t& carrierList = area.settlers_by_type[Value(SettlerType::Carrier)];
    if (!HasIdleCarriersToSpare(world, carrierList)) {
        return;
    }
    const std::uint32_t target = StorehouseTarget(world, area, pile);
    if (target == 0) {
        return;
    }
    const std::uint32_t carrier = NearestInList(world, carrierList, false, [&] { return static_cast<std::uint32_t>(pile.x); },
                                                [&] { return static_cast<std::uint32_t>(pile.y); });
    if (carrier == 0) {
        return;
    }
    CGameData_PileIncAmountLeaving(world, nullptr, number);
    CGameData_PileIncAmountComing(world, nullptr, target);
    if (world->piles[target].good != pile.good) {
        // The original loads only CL with the good, so the upper three bytes
        // of the argument are whatever PileIncAmountComing left in ECX;
        // SetPileGood uses only the low byte.
        world->SetPileGood(target, Value(pile.good));
    }
    Settler& s = world->settlers[carrier];
    UnlinkSettler(world, carrierList, carrier);
    CGameData_SetSettlerTarget(world, nullptr, carrier, pile.x, pile.y);
    s.job = Job::CarrierWalkToSourcePile;
    s.counter = 0;
    s.building = static_cast<std::uint16_t>(target);
    s.good = pile.good;
}

using RequestFn = decltype(&CGameData_RequestSettlerForBuilding);
S3RE_HOOK(0x004dacd0, CGameData_RequestSettlerForBuilding, RequestFn, Original_CGameData_RequestSettlerForBuilding,
          CGameData_RequestSettlerForBuilding);
using PileFn = decltype(&CGameData_DispatchPileCarrier);
S3RE_HOOK(0x005052c0, CGameData_DispatchPileCarrier, PileFn, Original_CGameData_DispatchPileCarrier,
          CGameData_DispatchPileCarrier);

}  // namespace s3re::game

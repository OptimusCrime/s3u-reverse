// What the economy step (CGameData::UpdateEconomy) uses: population counts, and sending settlers and carriers.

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
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

using layout::Building;
using layout::Player;
using layout::Settler;

constexpr std::uint8_t kFree = 0xff;  // Settler::owner / Building::owner of a free record

// Room the residences add to their owner's population limit.
constexpr std::uint32_t kSmallResidenceRoom = 10;
constexpr std::uint32_t kMediumResidenceRoom = 30;
constexpr std::uint32_t kLargeResidenceRoom = 100;

// The player record of an owner byte (no bound check).
Player& PlayerOf(CGameData* world, std::uint8_t owner) { return *(world->players + owner); }

// Civilians (class 0) and the special units of classes 10..29 (thieves, geologists, pioneers, mages) count towards the
// population; soldiers, donkeys, war machines and ships don't.
bool CountsAsPopulation(SettlerClass settlerClass) {
    const std::int32_t value = Value(settlerClass);
    return settlerClass == SettlerClass::Civilian || (value >= 10 && value <= 29);
}

}  // namespace

// 0x5104c0: Recounts each player's population (civilians and carriers) and the housing limit from the finished
// residences, and how many carriers are beyond that limit.
void CGameData::RecountPlayerPopulation() {
    for (Player& player : players) {
        player.population = 0;
        player.population_limit = player.population_limit_base;
        player.carriers = 0;
        player.surplus_carriers = 0;
    }
    for (std::uint32_t n = 1; n <= settler_high_water; ++n) {
        const Settler& settler = settlers[n];
        if (settler.owner == kFree || !CountsAsPopulation(ClassOf(settler))) {
            continue;
        }
        ++PlayerOf(this, settler.owner).population;
        if (settler.art == SettlerType::Carrier) {
            ++PlayerOf(this, settler.owner).carriers;
        }
    }
    for (std::uint32_t n = 1; n <= building_high_water; ++n) {
        const Building& building = buildings[n];
        if (building.owner == kFree || building.buildup != 0) {
            continue;
        }
        std::uint32_t& limit = PlayerOf(this, building.owner).population_limit;
        switch (building.art) {
        case BuildingType::SmallResidence: limit += kSmallResidenceRoom; break;
        case BuildingType::MediumResidence: limit += kMediumResidenceRoom; break;
        case BuildingType::LargeResidence: limit += kLargeResidenceRoom; break;
        default: break;
        }
    }
    for (Player& player : players) {
        const std::uint32_t population = player.population;
        if (population != 0 && population > player.population_limit) {
            // The limit's share of the population as a 16.16 fraction, applied to the carriers (truncating).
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

// 0x50e200: Gives a soldier who has just entered a military building the animation for his type, the building's type
// and the building's race.
void CGameData::SetTowerSoldierAnimation(std::uint32_t settler) {
    const Settler& soldier = settlers[settler];
    std::uint32_t kind = kTowerSoldierAnimation + SoldierAnimationIndex(soldier.art);
    const Building& building = buildings[soldier.building];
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
    SetSettlerAnimation(settler, kind);
}

S3RE_METHOD(0x005104c0, CGameData::RecountPlayerPopulation);
S3RE_METHOD(0x0050e200, CGameData::SetTowerSoldierAnimation);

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

void Notify(CGameData* world, std::uint32_t player, std::uint32_t kind, std::uint32_t x, std::uint32_t y) {
    world->NotifyLocalPlayer(player, kind, x, y);
}

layout::Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

// The settler of the list starting at `head` nearest to (x, y) by TileDistance(x, y, settler), the first of equals; settlers
// with the surplus flag are skipped if `skipSurplus`.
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
std::uint16_t& TypeList(Area& area, std::uint32_t type) { return *(area.settlers_by_type + type); }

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

// 0x4dacd0: Finds a worker of a type for a building: the nearest idle one of that type in the building's economy area,
// else a carrier who becomes one (directly, or after fetching the tool the job needs), if enough carriers are left.
// Notifies the player when carriers or a tool are missing. Returns the settler, or 0.
std::uint32_t CGameData::RequestSettlerForBuilding(std::uint32_t number, std::uint32_t type) {
    Building& b = buildings[number];
    const std::uint32_t areaNumber = TileAt(this, b.door_x, b.door_y).area;
    Area& area = areas[areaNumber];
    auto bx = [&] { return static_cast<std::uint32_t>(b.x); };
    auto by = [&] { return static_cast<std::uint32_t>(b.y); };

    // 1) An idle settler of the type.
    std::uint16_t& idle = TypeList(area, type);
    const std::uint32_t worker = NearestInList(this, idle, true, bx, by);
    if (worker != 0) {
        Settler& s = settlers[worker];
        UnlinkSettler(this, idle, worker);
        SetSettlerTarget(worker, b.door_x, b.door_y);
        s.job = Job::WalkToWork;
        s.counter = 0;
        s.building = static_cast<std::uint16_t>(number);
        return worker;
    }

    // 2) A carrier becomes one, if the area can spare him.
    const std::uint32_t civilians = CountAreaSettlersOfClass0(areaNumber);
    const std::uint32_t carriers = CountAreaSettlersOfType(areaNumber, Value(SettlerType::Carrier));
    if (area.settings_extra[0] * civilians / kPercent >= carriers) {
        if (!IsDiggerOrBuilder(type)) {
            Notify(this, b.owner, kNoticeNoCarriers, b.x, b.y);
        }
        return 0;
    }
    std::uint32_t tool = kNoTool;
    if (IsDiggerOrBuilder(type)) {
        // Diggers and builders have their own share of the civilians.
        const std::uint32_t count = CountAreaSettlersOfType(areaNumber, type);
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
        const std::uint32_t carrier = NearestInList(this, carrierList, true, bx, by);
        if (carrier == 0) {
            return 0;
        }
        Settler& s = settlers[carrier];
        UnlinkSettler(this, carrierList, carrier);
        s.building = static_cast<std::uint16_t>(number);
        SetSettlerTarget(carrier, b.door_x, b.door_y);
        s.job = Job::WalkToWork;
        s.counter = 0;
        s.art = Truncated<SettlerType>(type);
        return carrier;
    }

    // The carrier fetches the tool first.
    const std::uint32_t source = NearestToolPile(this, area, b, tool);
    if (source == 0) {
        // Diggers and builders without a shovel or hammer are not reported.
        if ((tool == Value(Good::Shovel) && type == Value(SettlerType::Digger)) ||
            (tool == Value(Good::Hammer) && type == Value(SettlerType::Builder))) {
            return 0;
        }
        const std::uint32_t kind = MissingToolNotification(tool);
        if (kind != 0) {
            Notify(this, b.owner, kind, b.x, b.y);
        }
        return 0;
    }
    const Pile& pile = piles[source];
    const std::uint32_t carrier = NearestInList(
        this, carrierList, true, [&] { return static_cast<std::uint32_t>(pile.x); },
        [&] { return static_cast<std::uint32_t>(pile.y); });
    if (carrier == 0) {
        return 0;
    }
    PileIncAmountLeaving(source);
    Settler& s = settlers[carrier];
    UnlinkSettler(this, carrierList, carrier);
    SetSettlerTarget(carrier, pile.x, pile.y);
    s.job = Job::CarrierWalkToTool;
    s.counter = 0;
    s.building = static_cast<std::uint16_t>(number);
    s.good = Truncated<Good>(tool);
    s.tool_type = static_cast<std::uint8_t>(type);
    return carrier;
}

namespace {

// 0x5052c0: whether the area's idle carrier list has at least four settlers.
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

// 0x5052c0: Sends the nearest idle carrier of the area to a pile whose goods are to be stored, choosing their
// destination: the nearest storehouse pile of that good with room (fuller ones count as farther), or an empty
// storehouse place (counted three times as far). Only if the area's setting for that good allows it and at least four
// carriers are idle.
void CGameData::DispatchPileCarrier(std::uint32_t number) {
    Pile& pile = piles[number];
    const std::uint32_t areaNumber = TileAt(this, pile.x, pile.y).area;
    Area& area = areas[areaNumber];
    if (*(area.settings5 + Value(pile.good)) == 0) {
        return;
    }
    std::uint16_t& carrierList = area.settlers_by_type[Value(SettlerType::Carrier)];
    if (!HasIdleCarriersToSpare(this, carrierList)) {
        return;
    }
    const std::uint32_t target = StorehouseTarget(this, area, pile);
    if (target == 0) {
        return;
    }
    const std::uint32_t carrier = NearestInList(
        this, carrierList, false, [&] { return static_cast<std::uint32_t>(pile.x); },
        [&] { return static_cast<std::uint32_t>(pile.y); });
    if (carrier == 0) {
        return;
    }
    PileIncAmountLeaving(number);
    PileIncAmountComing(target);
    if (piles[target].good != pile.good) {
        SetPileGood(target, Value(pile.good));
    }
    Settler& s = settlers[carrier];
    UnlinkSettler(this, carrierList, carrier);
    SetSettlerTarget(carrier, pile.x, pile.y);
    s.job = Job::CarrierWalkToSourcePile;
    s.counter = 0;
    s.building = static_cast<std::uint16_t>(target);
    s.good = pile.good;
}

S3RE_METHOD(0x004dacd0, CGameData::RequestSettlerForBuilding);
S3RE_METHOD(0x005052c0, CGameData::DispatchPileCarrier);

}  // namespace s3re::game

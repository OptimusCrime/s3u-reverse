// Settler targets and searches for settlers near a tile.
//
// Each player has an idle list per settler type (Player::settler_lists, linked through Settler::next / prev); the
// SendNearest... functions take the settler nearest to a place out of such a list (the first of equal ones) and send it
// there.

#include "game/enums/settler_types.h"
#include "game/enums/goods.h"
#include "game/enums/piles.h"
#include "game/enums/job_ids.h"
#include "game/enums/directions.h"
#include "game/raw.h"
#include "game/replacements.h"
#include "game/settlers/settler_groups.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

namespace s3re::game {

namespace {

using layout::Building;
using layout::Pile;
using layout::Player;
using layout::Settler;
using layout::Tile;

using Job = SettlerJob;

// FindNearbyOwnCatapult looks at the offset table entries 1..36 (the
// rings around the tile); PlaceSettlerNear at entries 0..999.
constexpr std::uint32_t kRingEntriesFirst = 1;
constexpr std::uint32_t kRingEntriesLast = 36;
constexpr std::uint32_t kPlaceEntries = 1000;

// The idle lists the Send* functions use: Player::settler_lists is indexed
// by settler type (player record +0x6e and +0x76).
constexpr std::size_t kIdleDonkeys = Value(SettlerType::Donkey);
constexpr std::size_t kIdleTradeShips = Value(SettlerType::TradeShip);
static_assert(offsetof(Player, settler_lists) + kIdleDonkeys * 2 == 0x6e);
static_assert(offsetof(Player, settler_lists) + kIdleTradeShips * 2 == 0x76);

// SetSettlerTarget: a new target forgets the cached path.
constexpr std::uint16_t kNoCachedStep = 0xffff;
constexpr std::uint8_t kPathModeNewTarget = 1;

// A trade ship is sent only from less than 40 tiles away.
constexpr std::uint32_t kMaxShipDistance = 40;

// A pile holds up to 8 units; a trade building's pile counts the units on
// the way to it in the high nibble of `leaving`.
constexpr std::int32_t kPileCapacity = 8;
constexpr std::uint8_t kOneUnitComing = 0x10;

// Tile (x, y) (wrapping).
Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) { return TileAtOffset(world, TileOffset(x, y)); }

}  // namespace

// 0x503610: Gives a settler a new place to walk to. Clears its remembered path so the path finder starts fresh. Used by
// nearly every job (45 places in the code).
void CGameData::SetSettlerTarget(std::uint32_t settler, std::uint32_t x, std::uint32_t y) {
    Settler& record = settlers[settler];
    if (this->IsOnMap(x, y)) {
        record.target_x = static_cast<std::uint16_t>(x);
        record.target_y = static_cast<std::uint16_t>(y);
    } else {
        record.target_x = record.x;
        record.target_y = record.y;
    }
    for (std::uint16_t& word : record.path_cache) {
        word = kNoCachedStep;
    }
    record.path_mode = kPathModeNewTarget;
    if (record.step_time == 0) {
        record.step_time = 1;
    }
}

// 0x50e8f0: Counts how many settlers of a list stand within some distance of a tile. Used when preparing what to draw
// (probably for on-screen indicators).
std::uint32_t CGameData::CountListSettlersNear(std::uint32_t first, std::uint32_t maxDistance, std::uint32_t x,
                                               std::uint32_t y, std::uint32_t value) {
    std::uint32_t count = 0;
    for (std::uint32_t settler = first; settler != 0; settler = settlers[settler].next) {
        const std::uint32_t sx = settlers[settler].x;
        const std::uint32_t sy = settlers[settler].y;
        if (TileAt(this, sx, sy).walk_region == value && TileDistance(x, y, sx, sy) < maxDistance) {
            ++count;
        }
    }
    return count;
}

// 0x50cdb0: Looks at the 36 tiles around a tile for a catapult of the same player. Original quirk, kept: without one it
// returns whatever settler (or 0) stood on the last tile looked at, or x if none of the tiles was on the map.
std::uint32_t CGameData::FindNearbyOwnCatapult(std::uint32_t settler, std::uint32_t x, std::uint32_t y) {
    std::uint32_t last = x;
    for (std::uint32_t entry = kRingEntriesFirst; entry <= kRingEntriesLast; ++entry) {
        const std::uint32_t tx = x + static_cast<std::uint32_t>(offsets[entry].dx);
        const std::uint32_t ty = y + static_cast<std::uint32_t>(offsets[entry].dy);
        if (!this->IsOnMap(tx, ty)) {
            continue;
        }
        last = TileAt(this, tx, ty).settler;
        if (last != 0 && settlers[last].art == SettlerType::Catapult &&
            settlers[last].owner == settlers[settler].owner) {
            break;
        }
    }
    return last;
}

S3RE_METHOD(0x00503610, CGameData::SetSettlerTarget);
S3RE_METHOD(0x0050e8f0, CGameData::CountListSettlersNear);
S3RE_METHOD(0x0050cdb0, CGameData::FindNearbyOwnCatapult);

// 0x50ce80: Puts a (new) settler on the nearest free, walkable tile around a position. Used when settlers are created,
// e.g. by player commands.
std::uint32_t CGameData::PlaceSettlerNear(std::uint32_t settler, std::uint32_t x, std::uint32_t y) {
    for (std::uint32_t entry = 0; entry < kPlaceEntries; ++entry) {
        const std::uint32_t tx = x + static_cast<std::uint32_t>(offsets[entry].dx);
        const std::uint32_t ty = y + static_cast<std::uint32_t>(offsets[entry].dy);
        const std::uint32_t size = map_size;
        if (tx >= size || ty >= size) {
            continue;
        }
        Tile& tile = TileAt(this, tx, ty);
        if (tile.settler != 0 || tile.walk_region == 0) {
            continue;
        }
        tile.settler = static_cast<std::uint16_t>(settler);
        Settler& record = settlers[settler];
        record.counter = 0;
        record.direction = RandomBelow6();
        record.x = static_cast<std::uint16_t>(tx);
        record.y = static_cast<std::uint16_t>(ty);
        return 1;
    }
    return 0;
}

S3RE_METHOD(0x0050ce80, CGameData::PlaceSettlerNear);

namespace {

// The nearest settler of the list at `head` to (x, y); 0 if the list is
// empty. `distance` gets its distance, `last` the last distance computed.
std::uint32_t NearestInList(CGameData* world, const std::uint16_t& head, std::uint32_t x, std::uint32_t y,
                            std::uint32_t& distance, std::uint32_t& last) {
    std::uint32_t best = 0;
    distance = 0xffffffffu;
    for (std::uint32_t settler = head; settler != 0; settler = world->settlers[settler].next) {
        last = TileDistance(x, y, world->settlers[settler].x, world->settlers[settler].y);
        if (last < distance) {
            distance = last;
            best = settler;
        }
    }
    return best;
}

void Unlink(CGameData* world, std::uint16_t& head, std::uint32_t settler) {
    Settler& record = world->settlers[settler];
    const std::uint32_t previous = record.prev;
    if (previous != 0) {
        world->settlers[previous].next = record.next;
    } else {
        head = record.next;
    }
    const std::uint32_t next = record.next;
    if (next != 0) {
        world->settlers[next].prev = record.prev;
    }
}

}  // namespace

// 0x4ddbd0: Assigns work: finds the nearest idle donkey of a player and sends it to a goods pile to pick up one or two
// units for a building.
void CGameData::SendNearestSettlerToPile(std::uint32_t pile, std::uint32_t player, std::uint32_t building) {
    std::uint16_t& head = players[player].settler_lists[kIdleDonkeys];
    if (head == 0) {
        return;
    }
    Pile& record = piles[pile];
    const std::uint32_t px = record.x;
    const std::uint32_t py = record.y;
    std::uint32_t distance = 0;
    std::uint32_t last = 0;
    const std::uint32_t best = NearestInList(this, head, px, py, distance, last);
    if (best == 0) {
        return;
    }
    std::uint8_t& leaving = record.leaving;
    leaving = static_cast<std::uint8_t>(leaving + 1);
    Unlink(this, head, best);
    SetSettlerTarget(best, record.x, record.y);
    Settler& donkey = settlers[best];
    donkey.job = Job::DonkeyWalkToPile;
    donkey.counter = 0;
    donkey.good = record.good;
    donkey.second_unit = 0;
    // A donkey carries two units when the pile has a second one to spare.
    if (record.amount != (leaving & 0x0f)) {
        leaving = static_cast<std::uint8_t>(leaving + 1);
        donkey.second_unit = 1;
    }
    donkey.building = static_cast<std::uint16_t>(building);
}

// 0x4ddd70: Sends the nearest idle trade ship of a player to a harbour (to the water two tiles in front of its
// landing), if one is close enough.
void CGameData::SendNearestSettlerToBuilding(std::uint32_t building) {
    const Building& record = buildings[building];
    // The opposite of the landing direction.
    const std::uint32_t direction = (record.dock_direction + kDirectionCount / 2) % kDirectionCount;
    const std::uint32_t x1 = NeighbourX(record.work_x, direction);
    const std::uint32_t y1 = NeighbourY(record.work_y, direction);
    const std::uint32_t x2 = NeighbourX(x1, direction);
    const std::uint32_t y2 = NeighbourY(y1, direction);
    const std::uint32_t player = record.owner;
    std::uint16_t& head = players[player].settler_lists[kIdleTradeShips];
    if (head == 0) {
        return;
    }
    std::uint32_t distance = 0;
    std::uint32_t last = 0;
    const std::uint32_t best = NearestInList(this, head, x2, y2, distance, last);
    if (best == 0 || distance >= kMaxShipDistance) {
        return;
    }
    Unlink(this, head, best);
    SetSettlerTarget(best, x2, y2);
    Settler& ship = settlers[best];
    ship.job = Job::ShipWalkToHarbour;
    ship.ship_walk = 0;
    ship.counter = 0;
    ship.building = static_cast<std::uint16_t>(building);
}

S3RE_METHOD(0x004ddbd0, CGameData::SendNearestSettlerToPile);
S3RE_METHOD(0x004ddd70, CGameData::SendNearestSettlerToBuilding);

namespace {

constexpr std::uint32_t kListCount = SettlerGroups::kGroups;

// QueueEvent's event type 5: a settler left the lists (args: settler, type, player).
constexpr std::uint32_t kEventSettlerRemoved = 5;

// Removes `value` from words[0..count): the rest moves down one place and the scan goes on at the next index, so of two
// adjacent copies the second stays.
template <typename Count>
void RemoveFromList(std::uint16_t* words, Count& count, std::uint32_t value) {
    for (std::uint32_t i = 0; i < static_cast<std::uint32_t>(count); ++i) {
        if (words[i] != value) {
            continue;
        }
        const std::uint32_t last = static_cast<std::uint32_t>(count) - 1;
        for (std::uint32_t j = i; j < last; ++j) {
            words[j] = words[j + 1];
        }
        count = static_cast<Count>(last);  // (unsigned: no overflow on the decrement)
    }
}

}  // namespace

// 0x50dff0: Takes a settler out of all the job/assignment lists it may be on, and announces the change as an event.
// Probably used when a settler dies or changes job.
void CGameData::RemoveSettlerFromLists(std::uint32_t settler) {
    const Settler& record = settlers[settler];
    QueueEvent(kEventSettlerRemoved, settler, Value(record.art), record.owner);
    const std::uint32_t player = record.owner;
    SettlerGroups& groups = GlobalSettlerGroups();
    for (std::uint32_t list = 0; list < kListCount; ++list) {
        RemoveFromList(groups.lists[list], groups.counts[list], settler);
    }
    for (std::uint32_t list = 0; list < kListCount; ++list) {
        RemoveFromList(active_settlers[player][list], active_settler_counts[player][list], settler);
    }
}

S3RE_METHOD(0x0050dff0, CGameData::RemoveSettlerFromLists);

namespace {

// Head of the player's settler list `list` (any list number).
std::uint16_t& WorkerListHead(CGameData* world, std::uint32_t player, std::uint32_t list) {
    return world->players[player].settler_lists[list];
}

}  // namespace

// 0x4db500: Finds a worker for a building: the nearest free settler of the needed kind that can walk there (same region
// of the map) and is close enough, takes it off the free list and sends it to the building.
std::uint32_t CGameData::SendNearestWorkerToBuilding(std::uint32_t building, std::uint32_t list,
                                                     std::uint32_t maxDistance) {
    const Building& record = buildings[building];
    const std::uint32_t bx = record.door_x;
    const std::uint32_t by = record.door_y;
    const std::uint32_t region = TileAt(this, bx, by).walk_region;
    const std::uint32_t player = record.owner;
    std::uint16_t& head = WorkerListHead(this, player, list);
    std::uint32_t best = 0xffffffffu;
    std::uint32_t chosen = 0;
    for (std::uint32_t settler = head; settler != 0; settler = settlers[settler].next) {
        const std::uint32_t sx = settlers[settler].x;
        const std::uint32_t sy = settlers[settler].y;
        if (TileAt(this, sx, sy).walk_region != region) {
            continue;
        }
        const std::uint32_t distance = TileDistance(record.x, record.y, sx, sy);
        if (distance < maxDistance && distance < best) {
            best = distance;
            chosen = settler;
        }
    }
    if (chosen == 0) {
        return 0;
    }
    Unlink(this, head, chosen);
    RemoveSettlerFromLists(chosen);
    SetSettlerTarget(chosen, record.door_x, record.door_y);
    Settler& worker = settlers[chosen];
    worker.job = Job::WalkToWork;
    worker.counter = 0;
    worker.building = static_cast<std::uint16_t>(building);
    return chosen;
}

namespace {

constexpr std::uint32_t kBuildingPiles = 6;
constexpr Good kFreePile = Good::Empty;  // a ring pile without a goods type yet
// A building's output pile (PileKind::Output) is scored by distance only.
// Score of other piles: 5 per unit more than (leaving + 1), plus the distance.
constexpr std::uint32_t kScorePerUnit = 5;

}  // namespace

// 0x4de0a0: A marketplace or harbour ordering goods: finds the best pile of the wanted goods in its area and the
// carrier nearest to that pile, and sends the carrier to bring a unit to one of the building's six stock piles.
void CGameData::FetchGoodsToTradeBuilding(std::uint32_t area, std::uint32_t building, std::uint32_t goods) {
    const Building& record = buildings[building];
    std::uint32_t source = 0;
    std::uint32_t bestScore = 0xffffffffu;
    for (std::uint32_t pile = areas[area].piles_by_goods[goods]; pile != 0; pile = piles[pile].next) {
        const Pile& p = piles[pile];
        const std::uint32_t amount = p.amount;
        const std::uint32_t leaving = p.leaving;
        if (amount == leaving) {
            continue;
        }
        std::uint32_t score = TileDistance(record.x, record.y, p.x, p.y);
        if (p.art != PileKind::Output) {
            // The original's 32-bit arithmetic: 0x7ffffffb * 2 = -10 (mod 2^32), so this is
            // 2 * (distance + 5 * (amount - leaving - 1)), compared unsigned.
            score = (amount * kScorePerUnit + score + (leaving + 1) * 0x7ffffffbu) * 2;
        }
        if (score < bestScore) {
            bestScore = score;
            source = pile;
        }
    }
    if (source == 0) {
        return;
    }
    // The area's settler list at +0x12a (settlers_by_type[0]).
    std::uint16_t& head = areas[area].settlers_by_type[0];
    const Pile& from = piles[source];
    std::uint32_t distance = 0;
    std::uint32_t last = 0;
    const std::uint32_t carrier = NearestInList(this, head, from.x, from.y, distance, last);
    if (carrier == 0) {
        return;
    }
    PileIncAmountLeaving(source);
    Unlink(this, head, carrier);
    ++trades[record.trade].coming[goods];
    const std::uint32_t first = record.pile_ring;
    std::uint32_t target = 0;
    std::uint32_t pile = first;
    // The last ring pile of these goods with room (units there plus units coming)...
    for (std::uint32_t k = 0; k < kBuildingPiles; ++k) {
        const Pile& p = piles[pile];
        if (Value(p.good) == goods && static_cast<std::int32_t>((p.leaving >> 4) + p.amount) < kPileCapacity) {
            target = pile;
        }
        pile = p.next;
    }
    // ... else the last one without goods.
    if (target == 0) {
        pile = first;
        for (std::uint32_t k = 0; k < kBuildingPiles; ++k) {
            if (piles[pile].good == kFreePile) {
                target = pile;
            }
            pile = piles[pile].next;
        }
        if (target == 0) {
            return;
        }
        piles[target].good = Truncated<Good>(goods);
    }
    piles[target].leaving += kOneUnitComing;
    SetSettlerTarget(carrier, from.x, from.y);
    Settler& s = settlers[carrier];
    s.job = Job::CarrierWalkToSourcePile;
    s.counter = 0;
    s.building = static_cast<std::uint16_t>(target);  // here: the destination pile
    s.good = Truncated<Good>(goods);
}

S3RE_METHOD(0x004de0a0, CGameData::FetchGoodsToTradeBuilding);

S3RE_METHOD(0x004db500, CGameData::SendNearestWorkerToBuilding);

}  // namespace s3re::game

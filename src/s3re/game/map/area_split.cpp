// The economy areas: creating one, moving the contents of an area to a new one, and splitting or joining areas when one of
// their tiles is blocked, freed or changes its owner. Plus the extra tiles of war machine workshops and shipyards.
//
// SplitAreaAtTile (a tile leaves its area): if none of its six neighbours is in the area, the area is freed; with 2..4 such
// neighbours they are marked (kTileFloodMark) and a walk follows the area's border from one of them, clearing the marks it
// meets. If all are met the area is still connected; else each neighbour still marked lies in a separate part, which gets a
// new area number (FloodMoveArea) and its share of the piles and settlers (MoveAreaContents). Marks stay on unvisited tiles.
//
// JoinAreasAtTile (a tile becomes free again): the tile joins the area of its first free neighbour of the same owner; every
// other neighbouring area is merged into that one (MergeAreaContents). Without such a neighbour it gets a new area.
//
// A change queues the events 4 and 6 for the areas.

#include "game/debug_log.h"
#include "game/enums/races.h"
#include "game/enums/settler_types.h"
#include "game/enums/buildings.h"
#include "game/enums/job_ids.h"
#include "game/enums/directions.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/record_lists.h"
#include "game/records.h"
#include "game/world.h"
#include "registration.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

using layout::Area;
using layout::kTileBlocked;
using layout::Pile;
using layout::Settler;
using layout::Tile;

// Marks the neighbours that SplitAreaAtTile's border walk still has to reach.
constexpr std::uint8_t kTileSplitMark = layout::kTileFloodMark;
// Where a tile's area word is, from the start of the world plus TileOffset.
constexpr std::uint32_t kTileAreaWordBytes =
    static_cast<std::uint32_t>(offsetof(CGameData, tiles) + offsetof(Tile, area));

constexpr std::uint8_t kFreeArea = 0xff;
constexpr std::uint8_t kNoOwner = 0xff;     // Tile::owner
constexpr std::uint32_t kLastArea = 0xfff;  // never handed out
constexpr std::uint32_t kGoodsTypes = layout::kGoodsTypes;
constexpr std::uint32_t kAreaSettlerListCount = layout::kSettlerTypes;
constexpr std::uint32_t kAreaCount51 = 51;
static_assert(sizeof(Area::condition_enabled) == kAreaCount51);
static_assert(sizeof(Area::counters_278) == kAreaCount51 * 2);

constexpr std::uint32_t kDirections = kDirectionCount;

constexpr std::uint32_t kPendingAreaEvent = 4;
constexpr std::uint32_t kAreaEvent = 6;

enum AreaByteArray : std::uint8_t { kGoodsShare, kTransportRank, kGoodsStored, kConditions };

std::uint8_t* AreaBytes(Area& area, AreaByteArray array) {
    switch (array) {
    case kGoodsShare: return area.goods_share;
    case kTransportRank: return area.transport_rank;
    case kGoodsStored: return area.goods_stored;
    default: return area.condition_enabled;
    }
}

// InitArea's fixed defaults (Area::settings_extra, +0x23e..+0x240).
constexpr std::uint8_t kSettingsExtraDefaults[3] = {20, 25, 25};

// One byte store of InitArea: AreaBytes(array)[index] = value (values in
// decimal; their meaning is not known yet).
struct ByteStore {
    AreaByteArray array;
    std::uint8_t index;
    std::uint8_t value;
};

// What a new area has for every race, and what each race adds; the rest is 0.
constexpr ByteStore kAreaDefaults[] = {
    {kConditions, 1, 16},     {kConditions, 2, 16},     {kConditions, 3, 12},     {kConditions, 4, 6},
    {kConditions, 7, 16},     {kConditions, 8, 16},     {kConditions, 9, 8},      {kConditions, 13, 16},
    {kConditions, 14, 8},     {kConditions, 16, 16},    {kConditions, 18, 16},    {kConditions, 22, 16},
    {kConditions, 23, 16},    {kConditions, 24, 8},     {kConditions, 26, 16},    {kConditions, 27, 16},
    {kConditions, 28, 8},     {kConditions, 30, 16},    {kConditions, 35, 16},    {kConditions, 39, 16},
    {kGoodsShare, 18, 16},    {kGoodsShare, 19, 12},    {kGoodsShare, 20, 8},     {kGoodsStored, 10, 1},
    {kGoodsStored, 12, 1},    {kGoodsStored, 13, 1},    {kGoodsStored, 14, 1},    {kGoodsStored, 15, 1},
    {kGoodsStored, 16, 1},    {kGoodsStored, 17, 1},    {kGoodsStored, 18, 1},    {kGoodsStored, 19, 1},
    {kGoodsStored, 20, 1},    {kGoodsStored, 32, 1},    {kTransportRank, 1, 1},   {kTransportRank, 2, 2},
    {kTransportRank, 3, 3},   {kTransportRank, 4, 7},   {kTransportRank, 5, 6},   {kTransportRank, 6, 24},
    {kTransportRank, 7, 5},   {kTransportRank, 8, 8},   {kTransportRank, 9, 11},  {kTransportRank, 10, 25},
    {kTransportRank, 11, 4},  {kTransportRank, 12, 17}, {kTransportRank, 13, 18}, {kTransportRank, 14, 19},
    {kTransportRank, 15, 20}, {kTransportRank, 16, 21}, {kTransportRank, 17, 22}, {kTransportRank, 18, 14},
    {kTransportRank, 19, 15}, {kTransportRank, 20, 16}, {kTransportRank, 22, 10}, {kTransportRank, 23, 12},
    {kTransportRank, 24, 9},  {kTransportRank, 26, 13}, {kTransportRank, 32, 23},
};

constexpr ByteStore kRomanDefaults[] = {
    {kConditions, 10, 8}, {kConditions, 15, 4}, {kConditions, 17, 8}, {kConditions, 43, 8}, {kTransportRank, 21, 26},
};

constexpr ByteStore kEgyptianDefaults[] = {
    {kConditions, 11, 8},  {kConditions, 19, 4},     {kConditions, 25, 8},
    {kConditions, 29, 8},  {kConditions, 42, 16},    {kConditions, 44, 8},
    {kGoodsStored, 28, 1}, {kTransportRank, 28, 27}, {kTransportRank, 29, 26},
};

constexpr ByteStore kAsianDefaults[] = {
    {kConditions, 5, 8},      {kConditions, 6, 4},      {kConditions, 12, 8},     {kConditions, 20, 16},
    {kConditions, 21, 16},    {kConditions, 45, 8},     {kTransportRank, 25, 29}, {kTransportRank, 27, 27},
    {kTransportRank, 30, 28}, {kTransportRank, 33, 26},
};

constexpr ByteStore kAmazonDefaults[] = {
    {kConditions, 42, 8},     {kConditions, 46, 8},     {kConditions, 47, 8},     {kConditions, 48, 8},
    {kConditions, 49, 8},     {kConditions, 50, 8},     {kTransportRank, 25, 29}, {kTransportRank, 28, 28},
    {kTransportRank, 34, 26}, {kTransportRank, 35, 27},
};

std::uint32_t TileAreaWord(CGameData* world, std::uint32_t x, std::uint32_t y) { return TileAt(world, x, y).area; }

std::uint8_t& TileFlags(CGameData* world, std::uint32_t x, std::uint32_t y) { return TileAt(world, x, y).flags; }

template <std::size_t N>
void StoreAll(Area& area, const ByteStore (&stores)[N]) {
    for (const ByteStore& store : stores) {
        AreaBytes(area, store.array)[store.index] = store.value;
    }
}

// Moves the members of a list whose tile is in area `area` to the front of another.
template <typename Record>
void MoveListMembers(CGameData* world, Record* records, std::uint16_t& from, std::uint16_t& to, std::uint32_t area) {
    for (std::uint32_t member = from; member != 0;) {
        const Record& record = records[member];
        const std::uint32_t next = record.next;
        if (TileAreaWord(world, record.x, record.y) == area) {
            Unlink(records, from, record);
            PushFront(records, to, member);
        }
        member = next;
    }
}

// Puts every member of a list at the front of another (one by one, so in reverse order; `source` keeps its head).
template <typename Record>
void PrependAll(Record* records, std::uint16_t source, std::uint16_t& target) {
    for (std::uint32_t member = source; member != 0;) {
        const std::uint32_t next = records[member].next;
        PushFront(records, target, member);
        member = next;
    }
}

// The economy settings of an area: what its player sets, and the made goods they are compared with.
void CopySettings(Area& to, const Area& from) {
    std::ranges::copy(from.goods_ordered, to.goods_ordered);
    std::ranges::copy(from.goods_share, to.goods_share);
    std::ranges::copy(from.goods_made, to.goods_made);
    std::ranges::copy(from.transport_rank, to.transport_rank);
    std::ranges::copy(from.goods_stored, to.goods_stored);
    std::ranges::copy(from.settings_extra, to.settings_extra);
    std::ranges::copy(from.condition_enabled, to.condition_enabled);
    to.setting_241 = from.setting_241;
}

}  // namespace

// 0x4e6510: Sets up a new area for a player: empty lists, and the default economy settings (probably goods distribution
// and priorities), which depend on the player's race.
void CGameData::InitArea(std::uint32_t area, std::uint32_t player) {
    QueuePendingEvent(kPendingAreaEvent, area, 0);
    QueueEvent(kAreaEvent, area, 0, 0);
    Area& r = areas[area];
    r.player = static_cast<std::uint8_t>(player);
    r.tile_count = 0;
    r.pile_list = 0;
    std::ranges::copy(kSettingsExtraDefaults, r.settings_extra);
    r.setting_241 = 1;
    std::ranges::fill(r.counters_242, std::uint8_t{0});
    for (std::uint16_t* const list : {r.piles_by_goods, r.requests_by_goods, r.trade_last, r.trade_first}) {
        std::fill_n(list, kGoodsTypes, std::uint16_t{0});
    }
    for (std::uint8_t* const array : {r.goods_ordered, r.transport_rank, r.goods_share, r.goods_stored, r.goods_made}) {
        std::fill_n(array, kGoodsTypes, std::uint8_t{0});
    }
    std::ranges::fill(r.settlers_by_type, std::uint16_t{0});
    std::ranges::fill(r.condition_enabled, std::uint8_t{0});
    std::ranges::fill(r.counters_278, std::uint16_t{0});
    StoreAll(r, kAreaDefaults);
    switch (players[player].race) {
    case Race::Roman: StoreAll(r, kRomanDefaults); break;
    case Race::Egyptian: StoreAll(r, kEgyptianDefaults); break;
    case Race::Asian: StoreAll(r, kAsianDefaults); break;
    case Race::Amazon: StoreAll(r, kAmazonDefaults); break;
    default: break;
    }
}

// 0x4e64c0: Finds an unused area number, sets it up for the player (InitArea) and returns it; 0 if all are in use.
std::uint32_t CGameData::AllocArea(std::uint32_t player) {
    std::uint32_t area = 1;
    while (areas[area].player != kFreeArea) {
        if (area == kLastArea) {
            return 0;
        }
        ++area;
    }
    if (area == kLastArea) {
        return 0;
    }
    if (area > area_high_water) {
        area_high_water = area;
    }
    InitArea(area, player);
    return area;
}

// 0x4e54f0: After part of an area became a new area, moves the goods piles and settlers lying in that part to the new
// area's lists, and gives the new area the old one's economy settings.
void CGameData::MoveAreaContents(std::uint32_t oldArea, std::uint32_t newArea) {
    QueuePendingEvent(kPendingAreaEvent, oldArea, 0);
    QueuePendingEvent(kPendingAreaEvent, newArea, 0);
    QueueEvent(kAreaEvent, oldArea, 0, 0);
    QueueEvent(kAreaEvent, newArea, 0, 0);
    Area& from = areas[oldArea];
    Area& to = areas[newArea];
    MoveListMembers(this, piles, from.pile_list, to.pile_list, newArea);
    for (std::uint32_t i = 0; i < kGoodsTypes; ++i) {
        MoveListMembers(this, piles, from.piles_by_goods[i], to.piles_by_goods[i], newArea);
        for (Area* list : {&from, &to}) {
            list->requests_by_goods[i] = 0;
            list->trade_last[i] = 0;
            list->trade_first[i] = 0;
        }
    }
    for (std::uint32_t i = 0; i < kAreaSettlerListCount; ++i) {
        MoveListMembers(this, settlers, from.settlers_by_type[i], to.settlers_by_type[i], newArea);
    }
    std::ranges::fill(from.counters_278, std::uint16_t{0});
    std::ranges::fill(to.counters_278, std::uint16_t{0});
    CopySettings(to, from);
}

// 0x4e5a20: When two areas grow together, moves all goods piles and settlers of one area into the other's lists; the
// bigger area's economy settings are kept.
void CGameData::MergeAreaContents(std::uint32_t into, std::uint32_t from) {
    QueuePendingEvent(kPendingAreaEvent, into, 0);
    QueuePendingEvent(kPendingAreaEvent, from, 0);
    QueueEvent(kAreaEvent, into, 0, 0);
    QueueEvent(kAreaEvent, from, 0, 0);
    Area& a = areas[into];
    Area& b = areas[from];
    PrependAll(piles, b.pile_list, a.pile_list);
    for (std::uint32_t i = 0; i < kGoodsTypes; ++i) {
        PrependAll(piles, b.piles_by_goods[i], a.piles_by_goods[i]);
        a.requests_by_goods[i] = 0;
        a.trade_last[i] = 0;
        a.trade_first[i] = 0;
    }
    for (std::uint32_t i = 0; i < kAreaSettlerListCount; ++i) {
        PrependAll(settlers, b.settlers_by_type[i], a.settlers_by_type[i]);
    }
    for (std::uint32_t k = 0; k < 3; ++k) {
        a.counters_242[k] = static_cast<std::uint8_t>(a.counters_242[k] + b.counters_242[k]);
    }
    if (a.tile_count < b.tile_count) {
        CopySettings(a, b);
    }
    std::ranges::fill(a.counters_278, std::uint16_t{0});
}

// 0x4e6150: When a tile becomes part of the land again (probably when it is no longer blocked), puts it into the area
// of its neighbours of the same owner, merging their areas if they were different, or into a new area if it has no such
// neighbour.
void CGameData::JoinAreasAtTile(std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAt(this, x, y);
    const std::uint32_t owner = tile.owner;
    std::uint32_t count = 0;
    std::uint32_t base = 0;
    for (std::uint32_t k = 0; k < kDirections; ++k) {
        const auto [nx, ny] = TileAround(this, x, y, k + 1);  // entries 1..6: the six neighbours
        const Tile& neighbour = TileAt(this, nx, ny);
        if ((neighbour.flags & kTileBlocked) != 0 || neighbour.owner != owner) {
            continue;
        }
        ++count;
        if (count == 1) {
            base = TileAreaWord(this, nx, ny);
            AssignTileToArea(x, y, base);
            continue;
        }
        const std::uint32_t other = TileAreaWord(this, nx, ny);
        if (other == base) {
            continue;
        }
        MergeAreaContents(base, other);
        FloodMoveArea(nx, ny, base);
        areas[other].player = kFreeArea;
        QueuePendingEvent(kPendingAreaEvent, other, 0);
        QueueEvent(kAreaEvent, other, 0, 0);
    }
    if (count == 0) {
        const std::uint32_t area = AllocArea(tile.owner);
        AssignTileToArea(x, y, area);
    }
}

// 0x4e5d50: When a tile leaves its area (e.g. it gets blocked), checks whether the rest of the area is still connected
// around it; parts that got cut off become new areas with their own piles and settlers, and an area with no tiles left
// next to it is freed.
void CGameData::SplitAreaAtTile(std::uint32_t x, std::uint32_t y) {
    const std::uint32_t area = TileAreaWord(this, x, y);
    RemoveTileFromArea(x, y);
    std::uint32_t count = 0;
    for (std::uint32_t k = 0; k < kDirections; ++k) {
        const auto [nx, ny] = TileAround(this, x, y, k + 1);
        if (TileAreaWord(this, nx, ny) == area) {
            ++count;
        }
    }
    if (count == 0) {
        areas[area].player = kFreeArea;
        QueuePendingEvent(kPendingAreaEvent, area, 0);
        QueueEvent(kAreaEvent, area, 0, 0);
        return;
    }
    if (count < 2 || count > 4) {
        return;
    }
    // Mark the neighbours in the area; the walk starts from the last one.
    std::uint32_t lastDirection = 0;
    for (std::uint32_t d = 0; d < kDirections; ++d) {
        const std::uint32_t nx = NeighbourX(x, d);
        const std::uint32_t ny = NeighbourY(y, d);
        if (!this->IsOnMap(nx, ny)) {
            continue;
        }
        if (TileAreaWord(this, nx, ny) == area) {
            TileFlags(this, nx, ny) |= kTileSplitMark;
            lastDirection = d;
        } else {
            TileFlags(this, nx, ny) &= static_cast<std::uint8_t>(~kTileSplitMark);
        }
    }
    const std::uint32_t startX = NeighbourX(x, lastDirection);
    const std::uint32_t startY = NeighbourY(y, lastDirection);
    std::uint32_t direction = lastDirection + 3;
    if (direction >= kDirections) {
        direction -= kDirections;
    }
    TileFlags(this, startX, startY) &= static_cast<std::uint8_t>(~kTileSplitMark);
    std::uint32_t cx = startX;
    std::uint32_t cy = startY;
    bool stepped = false;              // the walk has made its first step
    std::uint32_t firstDirection = 0;  // the direction of that step
    bool done = false;
    for (;;) {
        // Turn until a neighbour in the area is found (at most six tries).
        for (std::uint32_t tries = 0; tries < kDirections;) {
            const std::uint32_t tx = NeighbourX(cx, direction);
            const std::uint32_t ty = NeighbourY(cy, direction);
            if (this->IsOnMap(tx, ty) && TileAreaWord(this, tx, ty) == area) {
                if (stepped && cx == startX && cy == startY && firstDirection == direction) {
                    done = true;  // back at the first step
                }
                cx = tx;
                cy = ty;
                if (!stepped) {
                    stepped = true;
                    firstDirection = direction;
                }
                direction = direction == 0 ? kDirections - 1 : direction - 1;
                TileFlags(this, tx, ty) &= static_cast<std::uint8_t>(~kTileSplitMark);
                break;
            }
            ++tries;
            if (tries == kDirections && !stepped) {
                done = true;  // nothing to walk to
            }
            direction = direction == kDirections - 1 ? 0 : direction + 1;
        }
        // Still a marked neighbour left?
        std::uint32_t d = 0;
        while ((TileFlags(this, NeighbourX(x, d), NeighbourY(y, d)) & kTileSplitMark) == 0) {
            if (++d == kDirections) {
                return;  // all reached: the area is still connected
            }
        }
        if (done) {
            break;
        }
    }
    for (std::uint32_t d = 0; d < kDirections; ++d) {
        const std::uint32_t nx = NeighbourX(x, d);
        const std::uint32_t ny = NeighbourY(y, d);
        if (TileAreaWord(this, nx, ny) != area || (TileFlags(this, nx, ny) & kTileSplitMark) == 0) {
            continue;
        }
        const std::uint32_t newArea = AllocArea(TileAt(this, nx, ny).owner);
        FloodMoveArea(nx, ny, newArea);
        areas[newArea].player = areas[area].player;
        MoveAreaContents(area, newArea);
    }
}

// 0x51b6f0: Makes a tile impassable (e.g. when something is built or placed on it) and updates the regions and areas
// that the tile connected.
void CGameData::BlockTile(std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAt(this, x, y);
    const std::uint8_t flags = tile.flags;
    if ((flags & kTileBlocked) != 0) {
        return;
    }
    tile.flags = static_cast<std::uint8_t>(flags | kTileBlocked);
    if (tile.walk_region != 0) {
        SplitWalkRegionAt(x, y);
    }
    const std::uint16_t area = tile.area;
    if (area != 0 && area < layout::kTileAreaWater) {
        SplitAreaAtTile(x, y);
    }
    SplitWideRegionsAround(x, y);
}

// 0x51b770: Makes a blocked tile passable again (the opposite of BlockTile) and joins it to the regions and areas
// around it.
void CGameData::UnblockTile(std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAt(this, x, y);
    const std::uint8_t flags = tile.flags;
    if ((flags & kTileBlocked) == 0) {
        return;
    }
    tile.flags = static_cast<std::uint8_t>(flags & ~kTileBlocked);
    if (tile.walk_region == 0) {
        MergeWalkRegions(x, y);
    }
    if (tile.area == 0 && tile.owner != kNoOwner) {
        JoinAreasAtTile(x, y);
    }
    AssignWideRegionsAround(x, y);
}

// 0x51b5d0: Gives a tile that has no owner yet to a player (e.g. when territory grows), and puts it and the goods pile
// lying on it into that player's area.
void CGameData::SetOwnerOfFreeTile(std::uint32_t x, std::uint32_t y, std::uint32_t owner) {
    Tile& tile = TileAt(this, x, y);
    if (tile.owner != kNoOwner) {
        return;
    }
    tile.owner = static_cast<std::uint8_t>(owner);
    // (All 32 bits of the argument are compared.)
    if (tile.area != 0 || (tile.flags & kTileBlocked) != 0 || owner == kNoOwner) {
        return;
    }
    JoinAreasAtTile(x, y);
    AddTilePileToArea(x, y);
}

// 0x4ff3c0: The area's workshops start to count anew how many of each kind of tool and weapon they made.
void CGameData::ClearAreaGoodsMade(std::uint32_t area) {
    for (std::uint8_t& made : areas[area].goods_made) {
        made = 0;
    }
}

namespace {

using layout::Building;

using B = BuildingType;

// Building::workshop.units_left (+0x20) once the extra tiles are taken.
constexpr std::uint8_t kExtraDone = 0xfe;
constexpr BuildingType kShipyard = B::Shipyard;
constexpr BuildingType kCastle = B::Castle;

// Building::workshop.state: the high nibble is the state.
constexpr std::uint8_t kStateMask = 0xf0;
constexpr std::uint8_t kStateAmmunition = 0x20;    // making ammunition: done only while the stock is <= 24
constexpr std::uint8_t kStateTradeShip = 0x30;     // the shipyard launches a trade ship
constexpr std::uint8_t kStateFerry = 0x40;         // ... or a ferry
constexpr std::uint8_t kMaxAmmunition = 24;        // 0x18
constexpr std::uint16_t kNoShipPosition = 0xffff;  // Building::work_x unset
constexpr std::uint8_t kGone = 0xff;               // Settler::owner of a removed settler

// The offset (int32 dx, dy in S3.EXE's data) from a building's position to
// the centre of its seven extra tiles, for the four building types that
// have them (the war machine workshops and the large gong: the seven tiles
// where the machine they make stands); nullptr for other types.
const std::int32_t* ExtraTilesOffset(BuildingType type) {
    switch (type) {
    case B::CatapultWorkshop: return g_extraTilesCentre[0];
    case B::BallistaWorkshop: return g_extraTilesCentre[1];
    case B::CannonWorkshop: return g_extraTilesCentre[2];
    case B::LargeGong: return g_extraTilesCentre[3];
    default: return nullptr;
    }
}

// The seven extra tiles around the centre (cx, cy), in order.
constexpr std::int32_t kExtraTiles[7][2] = {{-1, -1}, {0, -1}, {-1, 0}, {0, 0}, {1, 0}, {0, 1}, {1, 1}};

// The shipyard's ship tile: two steps from the ship position (Building::work_x/work_y, +0x30/+0x32) in
// direction (Building::dock_direction + 3) % 6.
void ShipTile(const Building& record, std::uint32_t& direction, std::uint32_t& x, std::uint32_t& y) {
    direction = (record.dock_direction + kDirectionCount / 2) % kDirectionCount;  // the opposite direction
    x = NeighbourX(NeighbourX(record.work_x, direction), direction);
    y = NeighbourY(NeighbourY(record.work_y, direction), direction);
}

}  // namespace

// 0x4dd6f0: Takes the extra tiles a building needs beyond its site: blocks the seven tiles next to the war machine
// workshops and the large gong (where the machine they make stands), or, for a shipyard, launches the ship it has built
// onto its ship tile (a new ship settler). Marks the building as done.
void CGameData::TakeBuildingExtraTiles(std::uint32_t building) {
    Building& record = buildings[building];
    if (record.workshop.units_left == kExtraDone) {
        return;
    }
    const BuildingType type = record.art;
    if (const std::int32_t* offset = ExtraTilesOffset(type)) {
        if ((record.workshop.state & kStateMask) == kStateAmmunition) {
            if (record.ammunition <= kMaxAmmunition) {
                record.workshop.units_left = kExtraDone;
            }
            return;
        }
        const std::uint32_t cx = record.x + static_cast<std::uint32_t>(offset[0]);
        const std::uint32_t cy = record.y + static_cast<std::uint32_t>(offset[1]);
        if (type == B::LargeGong) {
            DebugLog(texts::kCentreXY, cx, cy);
        }
        for (const auto& step : kExtraTiles) {
            if (!IsFreeOfCatapultsNearby(cx + step[0], cy + step[1])) {
                return;
            }
        }
        for (const auto& step : kExtraTiles) {
            BlockTile(cx + step[0], cy + step[1]);
        }
        record.workshop.units_left = kExtraDone;
        return;
    }
    if (type != kShipyard || record.work_x == kNoShipPosition) {
        return;
    }
    std::uint32_t direction = 0;
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    ShipTile(record, direction, x, y);
    if (TileAt(this, x, y).settler != 0) {
        return;
    }
    const std::uint8_t state = record.workshop.state & kStateMask;
    std::uint32_t ship = 0;
    if (state == kStateTradeShip) {
        ship = this->CreateSettler(x, y, Value(SettlerType::TradeShip), record.owner);
    } else if (state == kStateFerry) {
        ship = this->CreateSettler(x, y, Value(SettlerType::Ferry), record.owner);
    } else {
        ship = record.work_y;  // (quirk) the position's y is taken for a settler number
    }
    if (ship == 0) {
        return;
    }
    // The original addresses the settler as settlers + (ship << 6), in 32 bits like this indexing.
    Settler& settler = settlers[ship];
    DebugLog(texts::kShipProduction, static_cast<std::uint32_t>(settler.art),
             static_cast<std::uint32_t>(settler.owner));
    settler.job = SettlerJob::ShipBeingBuilt;
    settler.slot = 0;
    settler.saved_animation = 0;
    settler.direction = (direction + 2) % kDirectionCount;
    record.workshop.units_left = kExtraDone;
}

// 0x4dda10: The opposite of TakeBuildingExtraTiles, probably when such a building is removed: frees the seven extra
// tiles again, or for a shipyard removes the ship standing on its ship tile.
void CGameData::ReleaseBuildingExtraTiles(std::uint32_t building) {
    const Building& record = buildings[building];
    const BuildingType type = record.art;
    if (const std::int32_t* offset = ExtraTilesOffset(type)) {
        // (The original also compares the state's high nibble with 0x14, which never matches.)
        const std::uint32_t cx = record.x + static_cast<std::uint32_t>(offset[0]);
        const std::uint32_t cy = record.y + static_cast<std::uint32_t>(offset[1]);
        for (const auto& step : kExtraTiles) {
            UnblockTile(cx + step[0], cy + step[1]);
        }
        return;
    }
    if (type != kShipyard || record.workshop.state == 0) {
        return;
    }
    std::uint32_t direction = 0;
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    ShipTile(record, direction, x, y);
    Tile& tile = TileAt(this, x, y);
    settlers[tile.settler].owner = kGone;
    tile.settler = 0;
}

// 0x4dfa60: For every castle (type 18, 0x12), unblocks one or two tiles at a fixed place next to it that depends on the
// owner's race (Romans: (x-2, y+3); Egyptians: (x, y+7) and (x, y+6)). Probably repairs tiles after a savegame is
// loaded.
void CGameData::UnblockCastleTiles() {
    std::uint32_t count = building_high_water;
    for (std::uint32_t building = 1; building <= count; ++building) {
        const Building& record = buildings[building];
        if (record.art == kCastle) {
            const std::uint32_t player = record.owner;
            const Race race = players[player].race;
            const std::uint32_t x = record.x;
            const std::uint32_t y = record.y;
            if (race == Race::Roman) {
                if ((TileFlags(this, x - 2, y + 3) & kTileBlocked) != 0) {
                    UnblockTile(x - 2, y + 3);
                }
            } else if (race == Race::Egyptian) {
                if ((TileFlags(this, x, y + 7) & kTileBlocked) != 0) {
                    UnblockTile(x, y + 7);
                }
                const std::uint32_t x2 = record.x;
                const std::uint32_t y2 = record.y;
                if ((TileFlags(this, x2, y2 + 6) & kTileBlocked) != 0) {
                    UnblockTile(x2, y2 + 6);
                }
            }
        }
        count = building_high_water;
    }
}

S3RE_METHOD(0x004ff3c0, CGameData::ClearAreaGoodsMade);
S3RE_METHOD(0x004dd6f0, CGameData::TakeBuildingExtraTiles);
S3RE_METHOD(0x004dda10, CGameData::ReleaseBuildingExtraTiles);
S3RE_METHOD(0x004dfa60, CGameData::UnblockCastleTiles);
S3RE_METHOD(0x004e6510, CGameData::InitArea);
S3RE_METHOD(0x004e64c0, CGameData::AllocArea);
S3RE_METHOD(0x004e54f0, CGameData::MoveAreaContents);
S3RE_METHOD(0x004e5a20, CGameData::MergeAreaContents);
S3RE_METHOD(0x004e6150, CGameData::JoinAreasAtTile);
S3RE_METHOD(0x004e5d50, CGameData::SplitAreaAtTile);
S3RE_METHOD(0x0051b6f0, CGameData::BlockTile);
S3RE_METHOD(0x0051b770, CGameData::UnblockTile);
S3RE_METHOD(0x0051b5d0, CGameData::SetOwnerOfFreeTile);

}  // namespace s3re::game

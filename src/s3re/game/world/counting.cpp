// Counting functions over the building and settler records (numbered from 1 up to the high-water mark). Player, type and job
// are compared as full 32-bit values.

#include "game/enums/settler_types.h"
#include "game/typed_fields.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using layout::Building;
using layout::Settler;
using layout::Tile;

constexpr std::uint8_t kFreeArea = 0xff;  // Area::player of an unused area record

// Counts buildings 1..count for which `match(record)` holds.
template <typename Match>
std::uint32_t CountBuildingsWhere(CGameData* world, Match match) {
    const std::uint32_t count = world->building_high_water;
    std::uint32_t found = 0;
    for (std::uint32_t i = 1; i <= count && i != 0; ++i) {
        found += match(world->buildings[i]) ? 1 : 0;
    }
    return found;
}

template <typename Match>
std::uint32_t CountSettlersWhere(CGameData* world, Match match) {
    const std::uint32_t count = world->settler_high_water;
    std::uint32_t found = 0;
    for (std::uint32_t i = 1; i <= count && i != 0; ++i) {
        found += match(world->settlers[i]) ? 1 : 0;
    }
    return found;
}

// The tile a settler stands on.
const Tile& SettlerTile(CGameData* world, const Settler& settler) {
    return TileAtOffset(world, TileOffset(settler.x, settler.y));
}

}  // namespace

// 0x515850: Counts a player's buildings of one type. Used by mission goals and the AI.
std::uint32_t CGameData::CountBuildings(std::uint32_t player, std::uint32_t type) {
    return CountBuildingsWhere(this, [&](const Building& b) { return b.owner == player && Value(b.art) == type; });
}

// 0x5158a0: Counts a player's finished (not under construction) buildings of one type.
std::uint32_t CGameData::CountBuildingsWithFlag21Clear(std::uint32_t player, std::uint32_t type) {
    return CountBuildingsWhere(
        this, [&](const Building& b) { return b.owner == player && Value(b.art) == type && b.buildup == 0; });
}

// 0x5159d0: Counts a player's finished buildings of one type that have a certain field set (meaning unknown; probably
// 'occupied/working').
std::uint32_t CGameData::CountBuildingsWithWord8(std::uint32_t player, std::uint32_t type) {
    return CountBuildingsWhere(this, [&](const Building& b) {
        return b.owner == player && Value(b.art) == type && b.buildup == 0 && b.worker != 0;
    });
}

// 0x515a30: Counts a player's settlers of one type. Used by mission goals and the AI.
std::uint32_t CGameData::CountSettlers(std::uint32_t player, std::uint32_t type) {
    return CountSettlersWhere(this, [&](const Settler& s) { return s.owner == player && Value(s.art) == type; });
}

// 0x515a80: Counts a player's settlers that currently do one job.
std::uint32_t CGameData::CountSettlersWithJob(std::uint32_t player, std::uint32_t job) {
    return CountSettlersWhere(this, [&](const Settler& s) { return s.owner == player && Value(s.job) == job; });
}

S3RE_METHOD(0x00515850, CGameData::CountBuildings);
S3RE_METHOD(0x005158a0, CGameData::CountBuildingsWithFlag21Clear);
S3RE_METHOD(0x005159d0, CGameData::CountBuildingsWithWord8);
S3RE_METHOD(0x00515a30, CGameData::CountSettlers);
S3RE_METHOD(0x00515a80, CGameData::CountSettlersWithJob);

namespace {

// Counts the settlers of the area's player that stand on their own tile in
// the area and for which `match(record)` holds.
template <typename Match>
std::uint32_t CountAreaSettlersWhere(CGameData* world, std::uint32_t area, Match match) {
    const std::uint32_t player = world->areas[area].player;
    if (player == kFreeArea) {
        return 0;
    }
    return CountSettlersWhere(world, [&](const Settler& s) {
        if (s.owner != player || !match(s)) {
            return false;
        }
        const Tile& tile = SettlerTile(world, s);
        const auto self = static_cast<std::uint32_t>(&s - world->settlers);
        return tile.settler == self && tile.area == area;
    });
}

}  // namespace

// 0x50e750: How many civilian settlers (not soldiers or special units) of an area's player stand inside the area;
// probably used by the economy to see how many workers/carriers an area has.
std::uint32_t CGameData::CountAreaSettlersOfClass0(std::uint32_t area) {
    return CountAreaSettlersWhere(this, area, [](const Settler& s) { return ClassOf(s) == SettlerClass::Civilian; });
}

// 0x50e820: How many settlers of one type (e.g. carriers) of an area's player stand inside the area.
std::uint32_t CGameData::CountAreaSettlersOfType(std::uint32_t area, std::uint32_t type) {
    return CountAreaSettlersWhere(this, area, [&](const Settler& s) { return Value(s.art) == type; });
}

S3RE_METHOD(0x0050e750, CGameData::CountAreaSettlersOfClass0);
S3RE_METHOD(0x0050e820, CGameData::CountAreaSettlersOfType);

}  // namespace s3re::game

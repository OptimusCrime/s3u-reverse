// Counting functions over the building and settler records.
//
// Buildings: world->buildings (0x3a-byte records at world+0x1499e64),
// numbered from 1 up to world->building_high_water (world+0x1499e60).
// Tested: owner +0x0, type +0x6, worker +0x8, buildup +0x21 (0 = finished).
// Settlers: world->settlers (0x40-byte records at world+0x12a5e60),
// numbered from 1 up to world->settler_high_water (world+0x12a5e5c).
// Tested: owner +0x0, type +0x1, job +0xe.
//
// Each function walks records 1..count and returns how many match; player,
// type and job arguments are compared as full 32-bit values with the
// zero-extended fields (so they stay plain dwords here, not enums). All:
// thiscall (ECX = world), two stack arguments, ret 8, EAX = the count.
//
// CGameData::CountBuildings (0x00515850): (player, type).
// CGameData::CountBuildingsWithFlag21Clear (0x005158a0): (player, type) and
//   buildup +0x21 == 0 (finished buildings).
// CGameData::CountBuildingsWithWord8 (0x005159d0): (player, type), buildup
//   +0x21 == 0 and worker +0x8 != 0.
// CGameData::CountSettlers (0x00515a30): (player, type).
// CGameData::CountSettlersWithJob (0x00515a80): (player, job +0xe).
//
// Settlers standing in an area (world->areas, 0x2e0 bytes at world+0xe145e8;
// player +0x0, 0xff = free). Both walk settlers 1..count (count re-read or
// not; nothing is written) and count those of the area's player that stand
// on their own tile (tile settler word +0x0 == the settler) whose area word
// (+0x14) equals the area (zero-extended, 32-bit compare). 0 when the area
// is free. Settler position +0x4/+0x6.
// CGameData::CountAreaSettlersOfClass0 (0x0050e750): (area): settlers whose
//   type's class (S3.EXE table 0x658f64) is SettlerClass::Civilian (0).
//   ret 4.
// CGameData::CountAreaSettlersOfType (0x0050e820): (area, type): settlers of
//   one type (byte +0x1, zero-extended compare). ret 8.

#include "game/enums/settler_types.h"
#include "game/typed_fields.h"
#include "game/world.h"
#include "hooks.h"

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

// The tile a settler stands on, with the original's 32-bit arithmetic.
const Tile& SettlerTile(CGameData* world, const Settler& settler) {
    return TileAtOffset(world, TileOffset(settler.x, settler.y));
}

}  // namespace

using CountFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t player,
                                           std::uint32_t value);

// Purpose: Counts a player's buildings of one type. Used by mission goals and the AI.
std::uint32_t __fastcall CGameData_CountBuildings(CGameData* world, void* /*edx*/,
                                                  std::uint32_t player, std::uint32_t type) {
    return CountBuildingsWhere(world, [&](const Building& b) { return b.owner == player && Value(b.art) == type; });
}

// Purpose: Counts a player's finished (not under construction) buildings of one type.
std::uint32_t __fastcall CGameData_CountBuildingsWithFlag21Clear(CGameData* world, void* /*edx*/,
                                                                 std::uint32_t player,
                                                                 std::uint32_t type) {
    return CountBuildingsWhere(world, [&](const Building& b) {
        return b.owner == player && Value(b.art) == type && b.buildup == 0;
    });
}

// Purpose: Counts a player's finished buildings of one type that have a certain field set (meaning unknown;
// probably 'occupied/working').
std::uint32_t __fastcall CGameData_CountBuildingsWithWord8(CGameData* world, void* /*edx*/,
                                                           std::uint32_t player,
                                                           std::uint32_t type) {
    return CountBuildingsWhere(world, [&](const Building& b) {
        return b.owner == player && Value(b.art) == type && b.buildup == 0 && b.worker != 0;
    });
}

// Purpose: Counts a player's settlers of one type. Used by mission goals and the AI.
std::uint32_t __fastcall CGameData_CountSettlers(CGameData* world, void* /*edx*/,
                                                 std::uint32_t player, std::uint32_t type) {
    return CountSettlersWhere(world, [&](const Settler& s) { return s.owner == player && Value(s.art) == type; });
}

// Purpose: Counts a player's settlers that currently do one job.
std::uint32_t __fastcall CGameData_CountSettlersWithJob(CGameData* world, void* /*edx*/,
                                                        std::uint32_t player, std::uint32_t job) {
    return CountSettlersWhere(world,
                              [&](const Settler& s) { return s.owner == player && Value(s.job) == job; });
}

S3RE_HOOK(0x00515850, CGameData_CountBuildings, decltype(&CGameData_CountBuildings), Original_CGameData_CountBuildings,
          CGameData_CountBuildings);
S3RE_HOOK(0x005158a0, CGameData_CountBuildingsWithFlag21Clear, decltype(&CGameData_CountBuildingsWithFlag21Clear),
          Original_CGameData_CountBuildingsWithFlag21Clear,
          CGameData_CountBuildingsWithFlag21Clear);
S3RE_HOOK(0x005159d0, CGameData_CountBuildingsWithWord8, decltype(&CGameData_CountBuildingsWithWord8),
          Original_CGameData_CountBuildingsWithWord8, CGameData_CountBuildingsWithWord8);
S3RE_HOOK(0x00515a30, CGameData_CountSettlers, decltype(&CGameData_CountSettlers), Original_CGameData_CountSettlers,
          CGameData_CountSettlers);
S3RE_HOOK(0x00515a80, CGameData_CountSettlersWithJob, decltype(&CGameData_CountSettlersWithJob),
          Original_CGameData_CountSettlersWithJob, CGameData_CountSettlersWithJob);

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

// Purpose: How many civilian settlers (not soldiers or special units) of an area's player stand inside
// the area; probably used by the economy to see how many workers/carriers an area has.
std::uint32_t __fastcall CGameData_CountAreaSettlersOfClass0(CGameData* world, void* /*edx*/, std::uint32_t area) {
    return CountAreaSettlersWhere(world, area,
                                  [](const Settler& s) { return ClassOf(s) == SettlerClass::Civilian; });
}

// Purpose: How many settlers of one type (e.g. carriers) of an area's player stand inside the area.
std::uint32_t __fastcall CGameData_CountAreaSettlersOfType(CGameData* world, void* /*edx*/, std::uint32_t area,
                                                           std::uint32_t type) {
    return CountAreaSettlersWhere(world, area, [&](const Settler& s) { return Value(s.art) == type; });
}

using CountAreaFn = decltype(&CGameData_CountAreaSettlersOfClass0);
S3RE_HOOK(0x0050e750, CGameData_CountAreaSettlersOfClass0, CountAreaFn,
          Original_CGameData_CountAreaSettlersOfClass0, CGameData_CountAreaSettlersOfClass0);
S3RE_HOOK(0x0050e820, CGameData_CountAreaSettlersOfType, decltype(&CGameData_CountAreaSettlersOfType), Original_CGameData_CountAreaSettlersOfType,
          CGameData_CountAreaSettlersOfType);

}  // namespace s3re::game

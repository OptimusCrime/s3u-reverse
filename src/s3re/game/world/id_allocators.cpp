// Free-id search in the world's three "in use" byte tables (walk regions, water bodies, wide regions). The functions return
// the lowest free id in 1..size-2 and raise the high-water mark if needed; they don't mark the id as used (the callers do). 0
// if there is none; id size-1 is never handed out.

#include "game/world.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

struct IdTable {
    std::uint32_t& (*highWaterMark)(CGameData* world);
    std::uint8_t* (*inUse)(CGameData* world);
    std::uint32_t size;
    std::size_t inUseOffset;  // for sizing test buffers
};

constexpr IdTable kWalkRegionIds{[](CGameData* w) -> std::uint32_t& { return w->walk_region_high_water; },
                                 [](CGameData* w) { return w->walk_region_used; }, 0x100,
                                 offsetof(CGameData, walk_region_used)};
constexpr IdTable kWaterBodyIds{[](CGameData* w) -> std::uint32_t& { return w->water_body_high_water; },
                                [](CGameData* w) { return w->water_body_used; }, 0x1000,
                                offsetof(CGameData, water_body_used)};
constexpr IdTable kWideRegionIds{[](CGameData* w) -> std::uint32_t& { return w->wide_region_high_water; },
                                 [](CGameData* w) { return w->wide_region_used; }, 0x2000,
                                 offsetof(CGameData, wide_region_used)};
static_assert(sizeof(CGameData::walk_region_used) == 0x100);
static_assert(sizeof(CGameData::water_body_used) == 0x1000);
static_assert(sizeof(CGameData::wide_region_used) == 0x2000);

std::uint32_t FindFreeId(CGameData* world, const IdTable& table) {
    const std::uint8_t* inUse = table.inUse(world);
    for (std::uint32_t id = 1; id < table.size - 1; ++id) {
        if (inUse[id] == 0) {
            auto& mark = table.highWaterMark(world);
            if (id > mark) {
                mark = id;
            }
            return id;
        }
    }
    return 0;
}

}  // namespace

// 0x51d5b0: Finds an unused number (1..254) for a new area/region and marks it as the highest in use. Used when regions
// are created.
std::uint32_t CGameData::NewWalkRegionId() { return FindFreeId(this, kWalkRegionIds); }

// 0x51d570: Finds an unused number for a water body (table of 4,096 ids).
std::uint32_t CGameData::NewWaterBodyId() { return FindFreeId(this, kWaterBodyIds); }

// 0x51c040: Finds an unused number for a wide region (table of 8,192 ids).
std::uint32_t CGameData::NewWideRegionId() { return FindFreeId(this, kWideRegionIds); }

S3RE_METHOD(0x0051d5b0, CGameData::NewWalkRegionId);
S3RE_METHOD(0x0051d570, CGameData::NewWaterBodyId);
S3RE_METHOD(0x0051c040, CGameData::NewWideRegionId);

}  // namespace s3re::game

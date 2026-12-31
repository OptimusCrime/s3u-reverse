// The world's basics: random numbers, free ids, neighbours on the map.

#include "game/enums/directions.h"
#include "game/world.h"
#include "tests/unit_test.h"

#include <cstdint>
#include <cstdlib>
#include <memory>

namespace s3re::game {
// game/world/random.cpp
void CGameData_SeedRandom_Impl(CGameData* world, std::uint32_t seed);
// game/map/map_directions.cpp
std::uint32_t NeighbourX(std::uint32_t x, std::uint32_t direction);
std::uint32_t NeighbourY(std::uint32_t y, std::uint32_t direction);
}  // namespace s3re::game

namespace s3re::game {
namespace {

struct Free {
    void operator()(void* block) const { std::free(block); }
};
using World = std::unique_ptr<CGameData, Free>;

// A world of zeros (22 MB): enough for functions that only read and write its fields.
World EmptyWorld() { return World(static_cast<CGameData*>(std::calloc(1, sizeof(CGameData)))); }

TEST(Random_IsTheOriginalsSequence) {
    // (Computed apart from our code, from the original's instructions: random.cpp.)
    const World world = EmptyWorld();
    CGameData_SeedRandom_Impl(world.get(), 1234);
    for (const int expected : {302, 6799, 43752, 14572, 25536, 29491, 4208, 14545}) {
        CHECK_EQUAL(expected, world->Random());
    }
    for (int i = 8; i < 99999; ++i) {
        world->Random();
    }
    CHECK_EQUAL(1656, world->Random());
}

TEST(Random_SeedWrapsAt16Bits) {
    const World world = EmptyWorld();
    CGameData_SeedRandom_Impl(world.get(), 0x10000 + 65000);
    for (const int expected : {64000, 65256, 686, 1985}) {
        CHECK_EQUAL(expected, world->Random());
    }
}

TEST(Random_Below6StaysBelow6) {
    const World world = EmptyWorld();
    CGameData_SeedRandom_Impl(world.get(), 7);
    std::uint32_t seen = 0;
    for (int i = 0; i < 1000; ++i) {
        const std::uint32_t value = world->RandomBelow6();
        CHECK(value < 6);
        seen |= 1u << value;
    }
    CHECK_EQUAL(0x3fu, seen);
}

TEST(Ids_LowestFreeOneAndTheMark) {
    const World world = EmptyWorld();
    CHECK_EQUAL(1u, world->FindFreeId256());
    world->walk_region_used[1] = 1;
    world->walk_region_used[2] = 1;
    world->walk_region_used[4] = 1;
    CHECK_EQUAL(3u, world->FindFreeId256());
    CHECK_EQUAL(3u, world->walk_region_high_water);
    for (auto& used : world->walk_region_used) {
        used = 1;
    }
    world->walk_region_used[0xff] = 0;  // the last id is never handed out
    CHECK_EQUAL(0u, world->FindFreeId256());
}

TEST(Map_ThreeStepsBackUndoThreeStepsForward) {
    for (std::uint32_t direction = 0; direction < kDirectionCount; ++direction) {
        const std::uint32_t opposite = (direction + 3) % kDirectionCount;
        const std::uint32_t x = NeighbourX(100, direction);
        const std::uint32_t y = NeighbourY(200, direction);
        CHECK(x != 100 || y != 200);
        CHECK_EQUAL(100u, NeighbourX(x, opposite));
        CHECK_EQUAL(200u, NeighbourY(y, opposite));
    }
}

}  // namespace
}  // namespace s3re::game

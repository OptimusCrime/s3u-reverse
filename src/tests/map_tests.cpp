// The map's grid: directions, distances, the table of offsets, and counting what stands on it.

#include "game/enums/buildings.h"
#include "game/enums/directions.h"
#include "game/enums/goods.h"
#include "game/enums/objects.h"
#include "game/enums/piles.h"
#include "game/enums/races.h"
#include "game/enums/settler_types.h"
#include "game/enums/terrain.h"
#include "game/replacements.h"
#include "game/world.h"
#include "tests/empty_world.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <set>
#include <utility>

namespace s3re::game {
// game/map/map_directions.cpp

int PreviousDirection(int direction);
int NextDirection(int direction);
int DirectionFromDelta(int dx, int dy);
// game/world/player_queries.cpp
int GoodAllowedForRace(std::uint32_t race, int good);

namespace {

// Steps between two tiles: a step may change both coordinates, but only in the same sense.
std::uint32_t Steps(int dx, int dy) {
    return static_cast<std::uint32_t>((dx >= 0) == (dy >= 0) ? std::max(std::abs(dx), std::abs(dy))
                                                             : std::abs(dx) + std::abs(dy));
}

TEST(Directions, TurningGoesRoundTheSix) {
    for (std::uint32_t direction = 0; direction < kDirectionCount; ++direction) {
        EXPECT_EQ((direction + 1) % kDirectionCount, NextDirection(direction));
        EXPECT_EQ(direction, PreviousDirection(NextDirection(direction)));
    }
}

TEST(Directions, ToANeighbourIsItsDirection) {
    for (std::uint32_t direction = 0; direction < kDirectionCount; ++direction) {
        const int dx = static_cast<int>(NeighbourX(10, direction)) - 10;
        const int dy = static_cast<int>(NeighbourY(10, direction)) - 10;
        EXPECT_EQ(direction, DirectionFromDelta(dx, dy));
        EXPECT_EQ(direction, DirectionFromDelta(50 * dx, 50 * dy));
    }
}

TEST(Directions, AStepTowardsATileComesNoFurtherFromIt) {
    for (int dx = -12; dx <= 12; ++dx) {
        for (int dy = -12; dy <= 12; ++dy) {
            if (dx == 0 && dy == 0) {
                continue;
            }
            const std::uint32_t direction = DirectionFromDelta(dx, dy);
            ASSERT_LT(direction, kDirectionCount);
            const int stepX = static_cast<int>(NeighbourX(100, direction)) - 100;
            const int stepY = static_cast<int>(NeighbourY(100, direction)) - 100;
            EXPECT_LE(Steps(dx - stepX, dy - stepY), Steps(dx, dy)) << dx << ", " << dy;
        }
    }
}

TEST(Distance, IsTheNumberOfSteps) {
    for (int dx = -5; dx <= 5; ++dx) {
        for (int dy = -5; dy <= 5; ++dy) {
            EXPECT_EQ(Steps(dx, dy), TileDistance(100, 100, 100 + dx, 100 + dy)) << dx << ", " << dy;
        }
    }
}

// The coordinates are compared without their signs: a place left of the map lies behind everything on it, and the
// distance to it can come out below zero (worked out from the original's comparisons, 0x4ff320).
TEST(Distance, ToAPlaceOffTheMap) {
    EXPECT_EQ(-11, static_cast<int>(TileDistance(10, 10, -1, -1)));
    EXPECT_EQ(-11, static_cast<int>(TileDistance(-1, -1, 10, 10)));
    EXPECT_EQ(5, static_cast<int>(TileDistance(10, 30, -5, 10)));
}

// The searches' table: every tile around a place once, the nearer ones first, six at a time (a tile and where it comes
// by turning it round the centre).
TEST(OffsetTable, NearestFirstAndEachOnce) {
    const World world = EmptyWorld();
    world->BuildOffsetTable();
    const auto& offsets = world->offsets;
    EXPECT_EQ(0, offsets[0].dx);
    EXPECT_EQ(0, offsets[0].dy);
    std::set<std::pair<int, int>> seen;
    // The square of the distance in tiles, on the grid of triangles.
    const auto squared = [&](int i) {
        const int dx = offsets[i].dx;
        const int dy = offsets[i].dy;
        return dx * dx + dy * dy - dx * dy;
    };
    int furthest = 0;
    for (int first = 1; first < 3333 * 6; first += 6) {
        const int distance = squared(first);
        for (int i = first; i < first + 6; ++i) {
            EXPECT_TRUE(seen.emplace(offsets[i].dx, offsets[i].dy).second) << i;
            EXPECT_EQ(distance, squared(i)) << i;
        }
        // (The original takes a row's height as 87 hundredths of a tile's width instead of 86.6: 1 % in the squares.)
        EXPECT_GE(distance, furthest * 0.99) << first;
        furthest = std::max(furthest, distance);
    }
    for (int i = 1; i <= 6; ++i) {
        EXPECT_EQ(1u, Steps(offsets[i].dx, offsets[i].dy));
    }
}

TEST(MapEdge, InsideAndBorder) {
    const World world = EmptyWorld();
    world->map_size = 64;
    EXPECT_EQ(1u, world->IsOnMap(0, 63));
    EXPECT_EQ(0u, world->IsOnMap(0, 64));
    EXPECT_EQ(0u, world->IsOnMap(static_cast<std::uint32_t>(-1), 5));
    EXPECT_EQ(1u, world->IsInsideMapBorder(1, 62));
    EXPECT_EQ(0u, world->IsInsideMapBorder(0, 30));
    EXPECT_EQ(0u, world->IsInsideMapBorder(30, 63));
}

TEST(Counting, BuildingsByOwnerTypeAndState) {
    const World world = EmptyWorld();
    world->building_high_water = 4;
    const auto put = [&](int number, std::uint8_t owner, BuildingType type, std::uint8_t buildup,
                         std::uint16_t worker) {
        world->buildings[number].owner = owner;
        world->buildings[number].art = type;
        world->buildings[number].buildup = buildup;
        world->buildings[number].worker = worker;
    };
    put(1, 2, BuildingType::Sawmill, 0, 7);
    put(2, 2, BuildingType::Sawmill, 1, 0);
    put(3, 3, BuildingType::Sawmill, 0, 0);
    put(4, 2, BuildingType::Sawmill, 0, 0);
    put(5, 2, BuildingType::Sawmill, 0, 0);  // above the highest number in use
    const std::uint32_t sawmill = Value(BuildingType::Sawmill);
    EXPECT_EQ(3u, world->CountBuildings(2, sawmill));
    EXPECT_EQ(2u, world->CountFinishedBuildings(2, sawmill));
    EXPECT_EQ(1u, world->CountOccupiedBuildings(2, sawmill));
    EXPECT_EQ(0u, world->CountBuildings(4, sawmill));
}

TEST(Counting, SettlersInAnAreaMustStandOnTheirTile) {
    const World world = EmptyWorld();
    constexpr std::uint16_t kArea = 5;
    world->areas[kArea].player = 1;
    world->settler_high_water = 3;
    for (std::uint16_t number = 1; number <= 3; ++number) {
        world->settlers[number].owner = 1;
        world->settlers[number].art = SettlerType::Carrier;
        world->settlers[number].x = 10;
        world->settlers[number].y = number;
        world->tiles[10][number].area = kArea;
        world->tiles[10][number].settler = number;
    }
    const std::uint32_t carrier = Value(SettlerType::Carrier);
    EXPECT_EQ(3u, world->CountAreaSettlersOfType(kArea, carrier));
    world->tiles[10][2].settler = 9;  // another one stands there
    EXPECT_EQ(2u, world->CountAreaSettlersOfType(kArea, carrier));
    world->tiles[10][3].area = kArea + 1;
    EXPECT_EQ(1u, world->CountAreaSettlersOfType(kArea, carrier));
    world->areas[kArea].player = 0xff;  // a free area
    EXPECT_EQ(0u, world->CountAreaSettlersOfType(kArea, carrier));
    EXPECT_EQ(3u, world->CountSettlers(1, carrier));
}

TEST(Piles, ABuildingsPileHasGoods) {
    const World world = EmptyWorld();
    world->buildings[3].piles[1] = 8;
    world->piles[8].amount = 2;
    EXPECT_EQ(0u, world->BuildingPileHasGoods(3, 1));  // no pile
    EXPECT_EQ(1u, world->BuildingPileHasGoods(3, 2));
    EXPECT_EQ(0u, world->BuildingPileHasGoods(3, 4));  // no such slot
    world->piles[8].amount = 0;
    EXPECT_EQ(0u, world->BuildingPileHasGoods(3, 2));
}

TEST(Terrain, ReplacedEverywhereButOnTheBorder) {
    const World world = EmptyWorld();
    world->map_size = 8;
    world->tiles[0][3].terrain = 16;
    world->tiles[1][1].terrain = 16;
    world->tiles[6][6].terrain = 16;
    world->tiles[7][3].terrain = 16;
    world->tiles[4][4].terrain = 32;
    world->ReplaceTerrainType(16, 48);
    EXPECT_EQ(16, world->tiles[0][3].terrain);
    EXPECT_EQ(48, world->tiles[1][1].terrain);
    EXPECT_EQ(48, world->tiles[6][6].terrain);
    EXPECT_EQ(16, world->tiles[7][3].terrain);
    EXPECT_EQ(32, world->tiles[4][4].terrain);
}

// A coast: land up to x = 19, the shore at 20, then water; the lake's own area begins at 25. The click is seven steps
// from the shore, straight to the left.
TEST(DockLine, FromTheClickedWaterToTheShoreNearestToTheDoor) {
    const World world = EmptyWorld();
    world->map_size = 64;
    world->BuildOffsetTable();
    for (int x = 0; x < 64; ++x) {
        for (int y = 0; y < 64; ++y) {
            auto& tile = world->tiles[x][y];
            tile.terrain = x < 20 ? kTerrainGrass : x == 20 ? kTerrainShore : kTerrainWater5;
            tile.area = x <= 20 ? 1 : x < 25 ? 0 : 2;
            tile.owner = 0xff;
        }
    }
    auto& building = world->buildings[1];
    building.door_x = 18;
    building.door_y = 30;
    building.owner = 0xff;
    world->PlaceDockLine(1, 27, 30);
    EXPECT_EQ(23, building.work_x);
    EXPECT_EQ(30, building.work_y);
    EXPECT_EQ(3, building.dock_direction);
    EXPECT_EQ(kObjectDockLine, world->tiles[21][30].object);
    EXPECT_EQ(kObjectDockLine, world->tiles[23][30].object);
    EXPECT_NE(kObjectDockLine, world->tiles[24][30].object);
}

TEST(Races, GoodsOnlySomeHave) {
    const auto allowed = [](Race race, Good good) { return GoodAllowedForRace(Value(race), Value(good)) != 0; };
    EXPECT_TRUE(allowed(Race::Roman, Good::Wine));
    EXPECT_FALSE(allowed(Race::Asian, Good::Wine));
    EXPECT_TRUE(allowed(Race::Asian, Good::Rice));
    EXPECT_TRUE(allowed(Race::Egyptian, Good::Beer));
    EXPECT_TRUE(allowed(Race::Amazon, Good::Mead));
    EXPECT_FALSE(allowed(Race::Roman, Good::Gems));
    for (const Race race : {Race::Roman, Race::Egyptian, Race::Asian, Race::Amazon}) {
        EXPECT_TRUE(allowed(race, Good::Coal));
    }
}

}  // namespace
}  // namespace s3re::game

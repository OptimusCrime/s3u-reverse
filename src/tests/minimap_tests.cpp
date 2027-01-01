// The minimap's pixels (map/minimap.cpp, 0x4fb720), one for each tile here, as colours of a screen with 5, 6 and 5 bits.

#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/tables.h"
#include "tests/job_world.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

namespace s3re::game {
namespace {

constexpr std::uint8_t kSeen = 7;  // Tile::draw_flags: in full sight
constexpr std::uint8_t kBorder = 0x40;
constexpr std::int32_t kOwners = 0;  // g_minimapMode
constexpr std::int32_t kTerrain = 2;

constexpr std::uint16_t Pixel(std::uint32_t red, std::uint32_t green, std::uint32_t blue) {
    return static_cast<std::uint16_t>((red / 8) << 11 | (green / 4) << 5 | blue / 8);
}

class MinimapPixels : public JobWorld {
protected:
    MinimapPixels() {
        g_pixelFormat.get() = {{0, 5, 11}, {32, 64, 32}};
        g_minimapWidth = kSize;
        g_minimapShowSettlers = 0;
        g_minimapShowBuildings = 0;
        g_minimapMode = kOwners;
        for (std::uint16_t player = 0; player < 3; ++player) {
            g_playerColourIndex[player] = player;
        }
        g_playerColours[kPlayer] = {200, 100, 40};
        g_playerColours[kEnemy] = {80, 160, 240};
        world->local_player = kPlayer;
        for (auto& column : world->tiles) {
            for (layout::Tile& tile : column) {
                tile.draw_flags = kSeen;
                tile.shade = 255;
            }
        }
    }
    std::uint16_t At(std::uint32_t x, std::uint32_t y) {
        world->BuildMinimap();
        return world->minimap[kSize * y + x];
    }
};

TEST_F(MinimapPixels, OwnersColoursFadeWithTheSight) {
    world->tiles[11][10].owner = kEnemy;
    world->tiles[12][10].owner = 0xff;
    world->tiles[13][10].draw_flags = 0;
    world->tiles[14][10].draw_flags = 1;
    EXPECT_EQ(Pixel(200, 100, 40), At(10, 10));
    EXPECT_EQ(Pixel(80, 160, 240), At(11, 10));
    EXPECT_EQ(Pixel(110, 110, 110), At(12, 10));
    EXPECT_EQ(0, At(13, 10));
    EXPECT_EQ(Pixel(200 / 7, 100 / 7, 40 / 7), At(14, 10));
}

TEST_F(MinimapPixels, SettlersAndBuildingsOnTheOwnersColours) {
    PutSettler(1, SettlerType::Carrier, kPlayer, 10, 10, SettlerJob::UnitIdle);
    PutSettler(2, SettlerType::Swordsman1, kPlayer, 11, 10, SettlerJob::UnitIdle);
    world->tiles[12][10].flags = layout::kTileBuildingFootprint;
    EXPECT_EQ(Pixel(200, 100, 40), At(11, 10));
    g_minimapShowSettlers = 1;  // fighters and the like
    EXPECT_EQ(0, At(11, 10));
    EXPECT_EQ(Pixel(200, 100, 40), At(10, 10));
    g_minimapShowSettlers = 2;  // all
    EXPECT_EQ(0, At(10, 10));
    world->tiles[10][10].draw_flags = 2;  // not well enough to be seen
    EXPECT_NE(0, At(10, 10));
    g_minimapShowBuildings = 1;  // half as bright
    EXPECT_EQ(Pixel(100, 50, 20), At(12, 10));
}

TEST_F(MinimapPixels, TheTerrainsColours) {
    g_minimapMode = kTerrain;
    world->tiles[11][10].terrain = kWater;
    EXPECT_EQ(Pixel(0x32, 0xc8, 0x32), At(10, 10));
    EXPECT_EQ(Pixel(0, 0, 0xff), At(11, 10));
}

TEST_F(MinimapPixels, SoldiersShowWhoseTheyAre) {
    g_minimapMode = kTerrain;
    g_minimapShowSettlers = 1;
    world->players[3].team = world->players[kPlayer].team;
    PutSettler(1, SettlerType::Swordsman1, kPlayer, 10, 10, SettlerJob::UnitIdle);
    PutSettler(2, SettlerType::Swordsman1, 3, 11, 10, SettlerJob::UnitIdle);
    PutSettler(3, SettlerType::Swordsman1, kEnemy, 12, 10, SettlerJob::UnitIdle);
    EXPECT_EQ(Pixel(0xff, 0xff, 0xff), At(10, 10));
    EXPECT_EQ(Pixel(0, 0xdc, 0xdc), At(11, 10));
    EXPECT_EQ(Pixel(0xff, 0, 0), At(12, 10));
}

TEST_F(MinimapPixels, AForeignThiefLooksLikeAtHome) {
    g_minimapMode = kTerrain;
    g_minimapShowSettlers = 2;
    layout::Settler& thief = PutSettler(1, SettlerType::Thief, kEnemy, 10, 10, SettlerJob::UnitIdle);
    EXPECT_EQ(Pixel(0xff, 0xff, 0xff), At(10, 10));  // on our land one of ours
    world->tiles[10][10].owner = kEnemy;
    EXPECT_EQ(Pixel(0xff, 0, 0), At(10, 10));
    world->tiles[10][10].owner = kPlayer;
    thief.flags |= 0x10;  // uncovered by a spell
    EXPECT_EQ(Pixel(0xff, 0, 0), At(10, 10));
    thief.flags = 0;
    g_minimapShowSettlers = 1;  // and not at all among the fighters
    EXPECT_EQ(Pixel(0x32, 0xc8, 0x32), At(10, 10));
}

TEST_F(MinimapPixels, BordersOfFriendAndEnemy) {
    g_minimapMode = kTerrain;
    world->tiles[10][10].draw_flags |= kBorder;
    world->tiles[11][10].draw_flags |= kBorder;
    world->tiles[11][10].owner = kEnemy;
    EXPECT_EQ(Pixel(0xa0, 0xa0, 0xa0), At(10, 10));
    EXPECT_EQ(Pixel(0xa0, 0, 0), At(11, 10));
}

TEST_F(MinimapPixels, TheSixtyFourSlicesAreTheWhole) {
    for (std::uint32_t x = 0; x < kSize; ++x) {
        for (std::uint32_t y = 0; y < kSize; ++y) {
            world->tiles[x][y].owner = (x * 7 + y * 3) % 5 < 2 ? kPlayer : kEnemy;
        }
    }
    world->BuildMinimap();
    const std::vector<std::uint16_t> whole(world->minimap, world->minimap + kSize * kSize);
    std::fill(world->minimap, world->minimap + kSize * kSize, std::uint16_t{0});
    for (std::uint32_t slice = 0; slice < 64; ++slice) {
        world->UpdateMinimapSlice(slice);
        EXPECT_EQ((slice + 1) * kSize,  // each pixel once
                  kSize * kSize - std::count(world->minimap, world->minimap + kSize * kSize, 0));
    }
    EXPECT_TRUE(std::equal(whole.begin(), whole.end(), world->minimap));
}

}  // namespace
}  // namespace s3re::game

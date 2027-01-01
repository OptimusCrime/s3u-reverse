// Parts of the simulation that can be tested alone: timers, the priority of sites, regions, map effects, the minimap, and the
// helpers of the computer players.

#include "game/ai/ai_helpers.h"
#include "game/ai/ai_layout.h"
#include "game/enums/job_ids.h"
#include "game/enums/terrain.h"
#include "game/economy/pile_choice.h"
#include "game/enums/piles.h"
#include "game/environment/map_effects.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "game/record_lists.h"
#include "game/settlers/ship_cargo.h"
#include "game/world.h"
#include "tests/empty_world.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <utility>
#include <vector>

namespace s3re::game {

namespace {

using layout::TimerType;

TEST(Timers, TakeTheFirstFreeRecordAndKeepTheLow16Bits) {
    const World world = EmptyWorld();
    world->AddTimer(TimerType::BuildingHit, 20, {3, 0x10005});
    world->AddTimer(TimerType::ShipHit, 7, {9, 50});
    EXPECT_EQ(2u, world->timer_high_water);
    EXPECT_EQ(TimerType::BuildingHit, world->timers[1].type);
    EXPECT_EQ(20, world->timers[1].countdown);
    EXPECT_EQ(3, world->timers[1].params[0]);
    EXPECT_EQ(5, world->timers[1].params[1]);
    // A freed record is used again, and nothing of the old one stays.
    world->timers[1].type = TimerType::Free;
    world->AddTimer(TimerType::SettlerFlags, 1, {8});
    EXPECT_EQ(TimerType::SettlerFlags, world->timers[1].type);
    EXPECT_EQ(0, world->timers[1].params[1]);
    EXPECT_EQ(2u, world->timer_high_water);
}

// Player::settler_lists: boards, stones, sites with any priority, builders, diggers; bit 7 marks a counter in use.
TEST(SitePriority, CountsSitesPerKindAndAltogether) {
    const World world = EmptyWorld();
    auto& counters = world->players[2].settler_lists;
    for (int number = 1; number <= 2; ++number) {
        world->buildings[number].owner = 2;
        world->buildings[number].request_flags = 1;
        world->buildings[number].buildup = 1;
        world->buildings[number].site.boards_missing = 4;
    }
    world->PrioritizeBoards(1);
    world->PrioritizeBoards(1);  // once is enough
    world->PrioritizeDiggers(1);
    world->PrioritizeBoards(2);
    EXPECT_EQ(0x80 + 2, counters[0]);
    EXPECT_EQ(0x80 + 1, counters[4]);
    EXPECT_EQ(2, counters[2]);
    world->PrioritizeStones(2);  // none are missing
    EXPECT_EQ(0, counters[1]);

    world->EndBoardsPriority(1);
    EXPECT_EQ(2, counters[2]);  // the diggers still go there first
    world->EndDiggersPriority(1);
    EXPECT_EQ(1, counters[2]);
    world->EndBoardsPriority(2);
    world->EndBoardsPriority(2);
    EXPECT_EQ(0, counters[0]);
    EXPECT_EQ(0, counters[2]);
    EXPECT_EQ(0, counters[4]);
}

TEST(SitePriority, NotForMoreThanTenSitesNorOneThatRests) {
    const World world = EmptyWorld();
    for (int number = 1; number <= 12; ++number) {
        world->buildings[number].request_flags = number == 1 ? 0 : 1;
        world->PrioritizeBuilders(static_cast<std::uint32_t>(number));
    }
    EXPECT_EQ(0, world->buildings[1].request_flags);
    EXPECT_EQ(1 + 8, world->buildings[11].request_flags);
    EXPECT_EQ(1, world->buildings[12].request_flags);
    EXPECT_EQ(10, world->players[0].settler_lists[2]);
}

TEST(PlayerCounters, NeverBelowZeroAndNotForNobody) {
    const World world = EmptyWorld();
    world->AddPlayerCounter(1, 4, 10);
    world->SubtractPlayerCounter(1, 4, 3);
    EXPECT_EQ(7, world->players[1].goods[4]);
    world->SubtractPlayerCounter(1, 4, 8);
    EXPECT_EQ(0, world->players[1].goods[4]);
    world->AddPlayerCounter(0xff, 4, 10);
    world->counters_disabled = 1;
    world->AddPlayerCounter(1, 4, 10);
    EXPECT_EQ(0, world->players[1].goods[4]);
}

// A lane of open tiles through blocked land falls apart when one is blocked and grows together when it is free again.
TEST(Regions, SplitAndMerge) {
    const World world = EmptyWorld();
    world->map_size = 16;
    world->BuildOffsetTable();
    for (std::uint32_t x = 0; x < 16; ++x) {
        for (std::uint32_t y = 0; y < 16; ++y) {
            world->tiles[x][y].flags = layout::kTileBlocked;
        }
    }
    for (std::uint32_t x = 2; x <= 8; ++x) {
        world->tiles[x][5].flags = 0;
        world->MergeWalkRegions(x, 5);
    }
    const std::uint8_t region = world->tiles[2][5].walk_region;
    EXPECT_NE(0, region);
    EXPECT_EQ(region, world->tiles[8][5].walk_region);

    world->tiles[5][5].flags = layout::kTileBlocked;
    world->SplitWalkRegionAt(5, 5);
    EXPECT_EQ(0, world->tiles[5][5].walk_region);
    EXPECT_EQ(world->tiles[2][5].walk_region, world->tiles[4][5].walk_region);
    EXPECT_EQ(world->tiles[6][5].walk_region, world->tiles[8][5].walk_region);
    EXPECT_NE(world->tiles[4][5].walk_region, world->tiles[6][5].walk_region);
    EXPECT_NE(0, world->tiles[6][5].walk_region);

    world->tiles[5][5].flags = 0;
    world->MergeWalkRegions(5, 5);
    for (std::uint32_t x = 2; x <= 8; ++x) {
        EXPECT_EQ(world->tiles[2][5].walk_region, world->tiles[x][5].walk_region) << x;
    }
}

TEST(RecordLists, PushAndUnlink) {
    const World world = EmptyWorld();
    layout::Settler* const settlers = world->settlers;
    std::uint16_t head = 0;
    for (std::uint32_t number = 1; number <= 3; ++number) {
        PushFront(settlers, head, number);
    }
    const auto numbers = [&] {
        std::vector<int> list;
        std::uint32_t previous = 0;
        for (std::uint32_t n = head; n != 0; n = settlers[n].next) {
            EXPECT_EQ(previous, settlers[n].prev);
            list.push_back(static_cast<int>(n));
            previous = n;
        }
        return list;
    };
    EXPECT_EQ((std::vector{3, 2, 1}), numbers());
    Unlink(settlers, head, settlers[2]);
    EXPECT_EQ((std::vector{3, 1}), numbers());
    Unlink(settlers, head, settlers[3]);
    EXPECT_EQ((std::vector{1}), numbers());
    Unlink(settlers, head, settlers[1]);
    EXPECT_EQ(0, head);
}

// From (50, 50): an output pile scores its distance, another one twice the distance and ten per unit beyond the first.
TEST(PileChoice, LowestScoreWithUnitsLeft) {
    const World world = EmptyWorld();
    layout::Building building{};
    building.x = 50;
    building.y = 50;
    layout::Area& area = world->areas[1];
    const auto put = [&](std::uint32_t number, int distance, PileKind kind, int amount, int leaving) {
        layout::Pile& pile = world->piles[number];
        pile.x = static_cast<std::uint16_t>(50 + distance);
        pile.y = 50;
        pile.art = kind;
        pile.amount = static_cast<std::uint8_t>(amount);
        pile.leaving = static_cast<std::uint8_t>(leaving);
        PushFront(world->piles, area.piles_by_goods[3], number);
    };
    EXPECT_EQ(0u, BestPileFor(world.get(), area, 3, building).pile);
    put(1, 2, PileKind::Dropped, 4, 4);  // all taken
    put(2, 10, PileKind::Dropped, 4, 1);
    EXPECT_EQ(2u, BestPileFor(world.get(), area, 3, building).pile);
    EXPECT_EQ(2u * 10 + 10 * 2, BestPileFor(world.get(), area, 3, building).score);
    put(3, 39, PileKind::Output, 8, 0);
    EXPECT_EQ(3u, BestPileFor(world.get(), area, 3, building).pile);
    EXPECT_EQ(39u, BestPileFor(world.get(), area, 3, building).score);
}

TEST(ShipCargo, FourPlaces) {
    layout::Settler ship{};
    AddShipCargo(ship, 0, Good::Coal, 8);
    AddShipCargo(ship, 1, Good::Gold, 3);
    AddShipCargo(ship, 2, Good::Board, 1);
    AddShipCargo(ship, 3, Good::Iron, 7);
    AddShipCargo(ship, 4, Good::Stone, 5);  // there is no fifth place
    const auto expect = [&](std::uint32_t place, Good good, std::uint32_t amount) {
        EXPECT_EQ(Value(good), ShipCargoAt(ship, place).good);
        EXPECT_EQ(amount, ShipCargoAt(ship, place).amount);
    };
    expect(0, Good::Coal, 8);
    expect(1, Good::Gold, 3);
    expect(2, Good::Board, 1);
    expect(3, Good::Iron, 7);
    EXPECT_EQ(0x38, ship.cargo_amounts01);
    EXPECT_EQ(0x71, ship.cargo_amounts23);
    ClearShipCargo(ship);
    for (std::uint32_t place = 0; place < kShipCargoPlaces; ++place) {
        EXPECT_EQ(0u, ShipCargoAt(ship, place).amount);
    }
}

// The edge terrains between two kinds of land (re/enums.md): each may lie beside the next one, but none may be left out.
TEST(Terrain, EdgesLieBetweenTwoKindsOfLand) {
    constexpr std::uint32_t kChains[][4] = {
        {0x10, 0x14, 0x41, 0x40},  // grass to desert
        {0x10, 0x15, 0x51, 0x50},  // grass to swamp
        {0x20, 0x23, 0x81, 0x80},  // mountain to snow
    };
    for (const auto& chain : kChains) {
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 4; ++j) {
                const bool beside = i - j >= -1 && i - j <= 1;
                // (The original has no rule for swamp and snow themselves, so nothing may lie beside them.)
                if (chain[i] != 0x50 && chain[i] != 0x80) {
                    EXPECT_EQ(beside, CGameData::CanTerrainsBorder(chain[i], chain[j])) << chain[i] << ", " << chain[j];
                }
            }
        }
    }
}

TEST(Jobs, AnIdleSettlerWalksAsideToMakeRoom) {
    for (const SettlerJob job : {SettlerJob::Nothing, SettlerJob::UnitIdle}) {
        EXPECT_TRUE(CGameData::IsIdleJob(job));
        EXPECT_FALSE(CGameData::IsStationaryJob(job));
        EXPECT_TRUE(CGameData::IsWalkingJob(CGameData::JobToMakeRoom(job)));
    }
}

TEST(MapEffects, APictureStaysAndASoundHasNone) {
    const EffectPlace place{100, 200, 10, 20};
    layout::MapEffect picture = EffectPicture(5, 12, place, EffectGraphic(13, 48));
    EXPECT_EQ(5u, picture.start_tick);
    EXPECT_EQ(12, picture.duration);
    EXPECT_EQ(picture.start_x, picture.end_x);
    EXPECT_EQ(200, picture.end_y);
    EXPECT_EQ(0xd0030u, picture.graphic);
    EXPECT_EQ(12, picture.frame_count);  // a new frame every tick
    EXPECT_EQ(12, picture.anim_period);
    EXPECT_EQ(0xffffffffu, picture.sound);
    SetEffectEnd(picture, {300, 400, 30, 40}, 7);
    EXPECT_EQ(100, picture.start_x);
    EXPECT_EQ(300, picture.end_x);
    EXPECT_EQ(40u, picture.end_tile_y);
    EXPECT_EQ(7, picture.arc);

    const layout::MapEffect sound = EffectSound(5, place, 96);
    EXPECT_EQ(96u, sound.sound);
    EXPECT_EQ(0xffffffffu, sound.graphic);
}

// A stone thrown from (100, 200) to (200, 100), 50 pixels up at the highest, in 10 ticks.
TEST(MapEffects, FlyInAnArcAndCountFrames) {
    layout::MapEffect stone = EffectPicture(5, 10, {100, 200, 10, 20}, 7);
    SetEffectEnd(stone, {200, 100, 20, 10}, 50);
    const auto at = [&](std::int32_t tick) {
        const layout::Point point = stone.PositionAt(tick);
        return std::pair(point.x, point.y);
    };
    EXPECT_EQ(std::pair(100, 200), at(5));
    EXPECT_EQ(std::pair(150, 150 - 50), at(10));
    EXPECT_EQ(std::pair(180, 120 - 20), at(13));
    EXPECT_EQ(std::pair(200, 100), at(15));
    EXPECT_EQ(15, stone.TileAt(10).x);
    EXPECT_EQ(15, stone.TileAt(10).y);

    stone.anim_period = 4;
    stone.frame_count = 8;
    stone.first_frame = 3;
    const DrawExtraSprite drawn = stone.DrawRecordAt(5 + 6, 36);  // half way through the second round of 4 ticks
    EXPECT_EQ(3 + 4, drawn.frame);
    EXPECT_EQ(36, drawn.param);
    EXPECT_EQ(7u, drawn.animation);
    EXPECT_EQ(0xffffffffu, drawn.sound);
}

// The colours of some tiles in a picture of 5, 6 and 5 bits, one pixel per tile.
TEST(Minimap, TerrainBordersAndUnseenLand) {
    const World world = EmptyWorld();
    world->map_size = 4;
    world->local_player = 1;
    world->players[1].team = 1;
    world->players[2].team = 2;
    g_pixelFormat = PixelFormat{{0, 5, 11}, {32, 64, 32}};
    g_minimapWidth = 4;
    g_minimapMode = 2;  // all terrains
    for (std::uint32_t x = 0; x < 4; ++x) {
        for (std::uint32_t y = 0; y < 4; ++y) {
            world->tiles[x][y].draw_flags = 7;
            world->tiles[x][y].shade = 255;
        }
    }
    const auto pixel = [](std::uint32_t red, std::uint32_t green, std::uint32_t blue) {
        return (red >> 3) << 11 | (green >> 2) << 5 | blue >> 3;
    };
    world->tiles[1][0].draw_flags = 0;
    world->tiles[2][0].terrain = 0x40;
    world->tiles[3][0].draw_flags = 7 | 0x40;
    world->tiles[3][0].owner = 1;
    world->tiles[0][1].draw_flags = 7 | 0x40;
    world->tiles[0][1].owner = 2;
    world->BuildMinimap();
    // Shade 255: (255 + 100) * 7 / 2485 is exactly the full brightness.
    EXPECT_EQ(pixel(0, 0, 255), world->minimap[0]);
    EXPECT_EQ(0u, world->minimap[1]);
    EXPECT_EQ(pixel(255, 255, 0), world->minimap[2]);
    EXPECT_EQ(pixel(160, 160, 160), world->minimap[3]);
    EXPECT_EQ(pixel(160, 0, 0), world->minimap[4]);
    // A slice redraws one pixel of every 8 x 8 and changes nothing here.
    const std::uint16_t before = world->minimap[0];
    world->minimap[0] = 1;
    world->UpdateMinimapSlice(0);
    EXPECT_EQ(before, world->minimap[0]);
    g_minimapWidth = 0;
    g_minimapMode = 0;
}

TEST(WrappedPosition, GoesRoundTheEdges) {
    ai::WrappedPos at(12, 21, 10, 8);
    EXPECT_EQ(2, at.x);
    EXPECT_EQ(5, at.y);
    at.SetPosition(0, 0);
    at.Step(4);  // up and left
    EXPECT_EQ(9, at.x);
    EXPECT_EQ(7, at.y);
    at.Step(1);  // and back
    EXPECT_EQ(0, at.x);
    EXPECT_EQ(0, at.y);
    EXPECT_EQ(3 + 2, at.Distance(3, 2));
    EXPECT_EQ(1 + 1, at.Distance(9, 7));
    EXPECT_EQ(5 + 4, at.Distance(5, 4));
}

TEST(WrappedPosition, SixStepsRoundATileComeBack) {
    ai::WrappedPos at(0, 0, 10, 8);
    for (std::uint32_t direction = 0; direction < 6; ++direction) {
        at.Step(direction);
    }
    EXPECT_EQ(0, at.x);
    EXPECT_EQ(0, at.y);
}

TEST(WordList, StaysPackedAtTheFront) {
    std::uint16_t list[3] = {0xffff, 0xffff, 0xffff};
    EXPECT_TRUE(AI_WordListInsert(4, list, 3));
    EXPECT_TRUE(AI_WordListInsert(5, list, 3));
    EXPECT_TRUE(AI_WordListInsert(6, list, 3));
    EXPECT_FALSE(AI_WordListInsert(7, list, 3));
    EXPECT_TRUE(AI_WordListRemove(4, list, 3));
    EXPECT_FALSE(AI_WordListRemove(4, list, 3));
    EXPECT_EQ(5, list[0]);
    EXPECT_EQ(6, list[1]);
    EXPECT_EQ(0xffff, list[2]);
}

}  // namespace

}  // namespace s3re::game

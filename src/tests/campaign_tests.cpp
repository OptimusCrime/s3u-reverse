// When a game is won or lost (logic/game_end_check.cpp, CLogicThread::CheckGameEnd 0x511c50): the goals of the campaigns'
// missions, which no recorded game plays.

#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/world.h"
#include "tests/game_tables.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <initializer_list>
#include <memory>

namespace s3re::game {
namespace {

constexpr std::int32_t kUndecided = -1;
constexpr std::int32_t kLost = 0;
constexpr std::int32_t kWon = 1;
constexpr std::int32_t kDrawn = 2;

class Campaign : public testing::Test {
protected:
    Campaign() {
        thread.world = std::make_unique<CGameData>();
        world().map_size = 640;
        world().local_player = 0;
        world().BuildOffsetTable();
        for (std::uint32_t player = 0; player < layout::kPlayers; ++player) {
            world().players[player].active = 1;
            world().players[player].team = static_cast<std::uint8_t>(player);
        }
        g_gameOutcome = kUndecided;
        g_gameTick = 1000;
        thread.last_game_end_check = 0;
        g_worldUpdateDisabled = 0;
    }
    ~Campaign() override {
        g_gameOutcome = kUndecided;
        g_gameTick = 0;
        g_campaignMission = 0;
        g_worldUpdateDisabled = 0;
    }

    CGameData& world() const { return *thread.world; }

    // A finished building; its tile belongs to the owner.
    layout::Building& Build(BuildingType type, std::uint8_t owner, std::uint32_t x, std::uint32_t y) {
        const std::uint32_t number = ++world().building_high_water;
        layout::Building& building = world().buildings[number];
        building = {};
        building.owner = owner;
        building.art = type;
        layout::Tile& tile = world().tiles[x][y];
        tile.owner = owner;
        tile.object_number = static_cast<std::uint16_t>(number);
        tile.flags |= layout::kTileHasBuilding;
        return building;
    }
    layout::Building& Tower(std::uint8_t owner) {
        return Build(BuildingType::SmallTower, owner, 5u + owner, ++towers_);
    }
    static void Destroy(layout::Building& building) { building.owner = 0xff; }
    void Settlers(std::uint32_t count, SettlerType type, std::uint8_t owner, std::uint32_t x, std::uint32_t y) {
        for (std::uint32_t k = 0; k < count; ++k) {
            const std::uint32_t number = ++world().settler_high_water;
            world().settlers[number].owner = owner;
            world().settlers[number].art = type;
            world().tiles[x + k % 5][y + k / 5].settler = static_cast<std::uint16_t>(number);
        }
    }
    // A pile with goods in the player's own area (area 1 + player).
    void Pile(Good good, std::uint8_t amount, std::uint8_t player, std::uint32_t x = 1, std::uint32_t y = 1) {
        const std::uint16_t number = ++piles_;
        layout::Area& area = world().areas[1 + player];
        area.player = player;
        world().area_high_water = 10;
        world().piles[number].good = good;
        world().piles[number].amount = amount;
        world().piles[number].next = area.piles_by_goods[Value(good)];
        area.piles_by_goods[Value(good)] = number;
        world().tiles[x][y].object_number = number;
    }
    // The outcome now, as if nothing had been decided before.
    std::int32_t Check(std::int32_t mission) {
        g_campaignMission = mission;
        g_gameOutcome = kUndecided;
        thread.last_game_end_check = g_gameTick - 50;
        thread.CheckGameEnd();
        return g_gameOutcome;
    }

    CLogicThread thread;

private:
    std::uint32_t towers_ = 0;
    std::uint16_t piles_ = 0;
};

TEST_F(Campaign, CheckedEveryFiftyTicksUntilItIsDecided) {
    constexpr std::uint8_t kNotChecked = 0xff;
    g_campaignMission = 1;
    Tower(0);
    thread.last_game_end_check = g_gameTick - 49;
    EXPECT_EQ(kNotChecked, thread.CheckGameEnd());
    EXPECT_EQ(kUndecided, g_gameOutcome);
    g_gameTick = g_gameTick + 1;
    EXPECT_EQ(kWon, thread.CheckGameEnd());
    g_gameTick = g_gameTick + 50;
    world().building_high_water = 0;  // lost now, but it has been won
    EXPECT_EQ(kNotChecked, thread.CheckGameEnd());
    EXPECT_EQ(kWon, g_gameOutcome);
}

// Most missions: these players must lose their last tower or castle, and the player mustn't.
TEST_F(Campaign, MissionsToDefeatSomebody) {
    struct Mission {
        std::int32_t number;
        std::initializer_list<std::uint8_t> enemies;
    };
    const Mission missions[] = {{1, {1}},     {8, {1}},       {9, {1}},  {11, {1}}, {18, {1}},   {19, {1}},
                                {20, {1}},    {21, {1}},      {99, {1}}, {14, {2}}, {4, {1, 2}}, {17, {1, 2}},
                                {24, {1, 2}}, {5, {2, 3, 4}}, {6, {2}},  {70, {2}}};
    for (const Mission& mission : missions) {
        SCOPED_TRACE(mission.number);
        world().building_high_water = 0;
        layout::Building& own = Tower(0);
        for (const std::uint8_t enemy : mission.enemies) {
            layout::Building& tower = Tower(enemy);
            EXPECT_EQ(kUndecided, Check(mission.number));
            Destroy(tower);
        }
        EXPECT_EQ(kWon, Check(mission.number));
        own.buildup = 1;  // only a site: no tower yet
        EXPECT_EQ(kLost, Check(mission.number));
    }
}

TEST_F(Campaign, RivalsWhoCollectGold) {
    Tower(0);
    Tower(2);
    Tower(4);
    Pile(Good::Gold, 60, 4);
    Pile(Good::Gold, 9, 4);
    EXPECT_EQ(kUndecided, Check(5));
    Pile(Good::Gold, 1, 4);
    EXPECT_EQ(kLost, Check(5));  // 70 in all
    Pile(Good::Gold, 99, 2);
    EXPECT_EQ(kUndecided, Check(6));
    Pile(Good::Gold, 1, 2);
    EXPECT_EQ(kLost, Check(6));  // 100
}

TEST_F(Campaign, PlacesToKeepOrToTake) {
    Tower(0);
    EXPECT_EQ(0, world().tiles[230][100].owner);
    EXPECT_EQ(kWon, Check(16));
    world().tiles[230][100].owner = 3;
    EXPECT_EQ(kLost, Check(16));

    Tower(1);
    Tower(2);
    world().tiles[250][70].owner = 1;
    world().tiles[280][100].owner = 2;
    EXPECT_EQ(kUndecided, Check(23));
    world().tiles[250][70].owner = world().tiles[280][100].owner = 3;  // anybody's but theirs
    EXPECT_EQ(kWon, Check(23));
}

TEST_F(Campaign, FourTowersToKeepInMission22) {
    for (int k = 0; k < 4; ++k) {
        Tower(0);
    }
    EXPECT_EQ(kWon, Check(22));
    world().buildings[2].owner = 0xff;
    EXPECT_EQ(kLost, Check(22));
}

TEST_F(Campaign, SoldiersOfAnAlly) {
    Tower(0);
    Tower(1);
    Settlers(99, SettlerType::Bowman2, 1, 20, 20);
    Settlers(5, SettlerType::Digger, 1, 30, 50);
    Settlers(5, SettlerType::Bowman2, 0, 30, 60);
    EXPECT_EQ(kUndecided, Check(27));
    Settlers(1, SettlerType::Pikeman3, 1, 40, 60);
    EXPECT_EQ(kWon, Check(27));
}

// The marketplace of an ally at (412, 504) sends 100 stones to the local player's.
TEST_F(Campaign, AnAllysMarketplaceTradesInMission34) {
    Tower(0);
    Tower(1);
    Tower(2);
    layout::Building& market = Build(BuildingType::Marketplace, 1, 412, 504);
    market.trade = 3;
    const layout::Trade& trade = world().trades[3];
    world().trades[3] = {};
    EXPECT_EQ(kUndecided, Check(34));
    EXPECT_EQ(0, trade.ordered[Value(Good::Stone)]);  // an enemy's
    world().players[1].team = world().players[0].team;
    EXPECT_EQ(kUndecided, Check(34));
    EXPECT_EQ(100, trade.ordered[Value(Good::Stone)]);
    EXPECT_EQ(2, trade.mode);
    EXPECT_EQ(0xffff, trade.route_x[0]);
    EXPECT_EQ(121, trade.route_x[3]);
    EXPECT_EQ(557, trade.route_y[3]);
}

TEST_F(Campaign, GoodsAtThreePlacesInMission41) {
    Tower(0);
    for (const Good good : {Good::Fish, Good::Iron}) {
        const std::uint32_t shift = good == Good::Iron ? 2 : 0;
        Pile(good, 8, 0, 93 + shift, 43);
        Pile(good, 8, 0, 93 + shift, 45);
        Pile(good, 16, 3, 40 + shift, 250);  // whose land it is doesn't matter
    }
    Pile(Good::Fish, 16, 0, 103 + 43, 381);
    EXPECT_EQ(kUndecided, Check(41));
    Pile(Good::Iron, 16, 0, 103 + 42, 381 + 44);  // 44 tiles away, one too far
    EXPECT_EQ(kUndecided, Check(41));
    Pile(Good::Iron, 16, 0, 103 + 42, 381 + 43);
    EXPECT_EQ(kWon, Check(41));
}

// (Mission 45 is won, not lost, without any tower of one's own: as in the original.)
TEST_F(Campaign, TowersToHold) {
    EXPECT_EQ(kLost, Check(42));
    EXPECT_EQ(kWon, Check(45));
    Tower(0);
    EXPECT_EQ(kLost, Check(42));  // not there
    Build(BuildingType::SmallTower, 0, 196, 67);
    Build(BuildingType::LargeTower, 0, 202, 53);
    Build(BuildingType::SmallTower, 0, 252, 54);
    layout::Building& last = Build(BuildingType::SmallTower, 3, 278, 70);
    EXPECT_EQ(kUndecided, Check(42));
    last.owner = 0;
    EXPECT_EQ(kWon, Check(42));
    last.art = BuildingType::Castle;  // not a tower
    EXPECT_EQ(kLost, Check(42));
}

TEST_F(Campaign, GoldMinesInMission43) {
    Tower(0);
    layout::Building& mine = Build(BuildingType::GoldMine, 1, 100, 100);
    Pile(Good::Gold, 119, 1);
    EXPECT_EQ(kUndecided, Check(43));
    Pile(Good::Gold, 1, 1);
    EXPECT_EQ(kLost, Check(43));
    Destroy(mine);
    EXPECT_EQ(kWon, Check(43));  // that counts first
}

// A mage of player 1 appears beside the dark land and casts there, and player 1 gets 30 mana, at each check from tick 65,625 on.
TEST_F(Campaign, AMageAppearsInMission51) {
    Tower(0);
    world().tiles[207][358].terrain = 0x80;
    world().players[1].mana = 0;
    g_gameTick = 65624;
    EXPECT_EQ(kUndecided, Check(51));
    EXPECT_EQ(0, world().players[1].mana);
    g_gameTick = 65625;
    world().tiles[222][342].flags |= layout::kTileBlocked;
    EXPECT_EQ(kUndecided, Check(51));
    EXPECT_EQ(30, world().players[1].mana);
    EXPECT_EQ(0, world().tiles[222][342].settler);
    const std::uint32_t mage = world().tiles[222 + world().offsets[1].dx][342 + world().offsets[1].dy].settler;
    ASSERT_NE(0u, mage);
    EXPECT_EQ(SettlerType::Mage, world().settlers[mage].art);
    EXPECT_EQ(1, world().settlers[mage].owner);
}

TEST_F(Campaign, FiveSoldiersAtAPlaceInMission51) {
    Tower(0);
    world().players[0].soldier_strength = 197;
    Settlers(4, SettlerType::Swordsman1, 0, 157, 394);
    EXPECT_EQ(kUndecided, Check(51));
    Settlers(1, SettlerType::Swordsman1, 0, 157, 396);
    EXPECT_EQ(kWon, Check(51));
    world().players[0].soldier_strength = 196;
    EXPECT_EQ(kUndecided, Check(51));
}

// Both halves of the land to settle have the row y = 270: a residence there counts twice where they meet, as in the original.
TEST_F(Campaign, ResidencesInMission56) {
    Tower(0);
    Build(BuildingType::LargeResidence, 0, 261, 100);  // too far west
    Build(BuildingType::LargeResidence, 0, 459, 300);
    Build(BuildingType::LargeResidence, 0, 460, 401);  // too far south
    Build(BuildingType::LargeResidence, 0, 262, 0);
    Build(BuildingType::LargeResidence, 0, 460, 400);
    Build(BuildingType::LargeResidence, 0, 639, 300);
    EXPECT_EQ(kUndecided, Check(56));
    Build(BuildingType::LargeResidence, 0, 500, 270);
    EXPECT_EQ(kWon, Check(56));
}

TEST_F(Campaign, GongsToDestroyInTimeInMission66) {
    EXPECT_EQ(kLost, Check(66));  // nobody left
    Settlers(1, SettlerType::Digger, 0, 50, 50);
    layout::Building& gong = Build(BuildingType::LargeGong, 2, 260, 551);
    g_gameTick = 70311;
    EXPECT_EQ(kUndecided, Check(66));
    g_gameTick = 70312;
    EXPECT_EQ(kLost, Check(66));
    Destroy(gong);
    world().tiles[260][551].flags = 0;  // anybody's counts while it stands
    EXPECT_EQ(kUndecided, Check(66));   // too late to win
    g_gameTick = 70311;
    EXPECT_EQ(kWon, Check(66));
}

// Ten Amazons are to be converted once player 2 is defeated, and player 1 defeated too (0x513fbd..0x514036).
TEST_F(Campaign, ConvertedAmazonsInMission67) {
    Tower(0);
    layout::Building& first = Tower(1);
    layout::Building& second = Tower(2);
    std::int32_t& state = world().players[0].mission_state;
    state = 0;
    EXPECT_EQ(kUndecided, Check(67));
    EXPECT_EQ(0, state);
    Destroy(second);
    EXPECT_EQ(kUndecided, Check(67));
    EXPECT_EQ(0x1000, state);  // they count from now on
    Destroy(first);
    state += 9;
    EXPECT_EQ(kUndecided, Check(67));
    state += 1;
    EXPECT_EQ(kWon, Check(67));
}

TEST_F(Campaign, TowersToHoldForTenMinutesInMission68) {
    world().players[0].mission_state = 0;
    Build(BuildingType::SmallTower, 0, 180, 483);
    Build(BuildingType::SmallTower, 0, 235, 497);
    g_gameTick = 56249;
    EXPECT_EQ(kUndecided, Check(68));
    g_gameTick = 56250;
    EXPECT_EQ(kLost, Check(68));  // not in time
    layout::Building& third = Build(BuildingType::SmallTower, 0, 238, 542);
    g_gameTick = 50000;
    EXPECT_EQ(kUndecided, Check(68));
    g_gameTick = 50000 + 9374;
    EXPECT_EQ(kUndecided, Check(68));
    EXPECT_EQ(0u, g_worldUpdateDisabled);
    g_gameTick = 50000 + 9375;
    EXPECT_EQ(kWon, Check(68));
    EXPECT_EQ(1u, g_worldUpdateDisabled);  // the world stands still for the film
    third.owner = 2;
    EXPECT_EQ(kLost, Check(68));
}

// The goods to collect more of than all others together; the time is given in minutes of ticks of 64 ms.
TEST_F(Campaign, ObjectivesWhenTheTimeIsUp) {
    CGameData& w = world();
    w.objectives_enabled = 1;
    w.objective_timeout = 15;
    for (std::uint8_t& good : w.objectives) {
        good = Value(Good::Wine);
    }
    w.players[1].team = w.players[0].team;
    w.players[0].goods[Value(Good::Wine)] = 10;
    w.players[1].goods[Value(Good::Wine)] = 11;
    w.players[2].goods[Value(Good::Wine)] = 20;
    Tower(0);
    Tower(1);
    g_gameTick = 14062;  // 15 * 60000 / 64 = 14062.5
    EXPECT_EQ(kWon, Check(1));
    w.players[3].goods[Value(Good::Wine)] = 1;
    EXPECT_EQ(kDrawn, Check(1));
    w.players[3].goods[Value(Good::Wine)] = 2;
    EXPECT_EQ(kLost, Check(1));
    g_gameTick = 14061;
    EXPECT_EQ(kUndecided, Check(1));
}

}  // namespace
}  // namespace s3re::game

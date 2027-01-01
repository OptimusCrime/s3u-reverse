// Trade: ships between harbours and donkeys between marketplaces (settlers/jobs/settler_jobs_special.cpp).

#include "game/settlers/ship_cargo.h"
#include "tests/job_world.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <initializer_list>

namespace s3re::game {
namespace {

using Job = SettlerJob;

constexpr std::uint16_t kUnset = 0xffff;
constexpr std::uint16_t kTrade = 3;

class TradeJobs : public JobWorld {
protected:
    TradeJobs() {
        SetTable(g_tradeShipPlaces, 0, {3, 4, 2, 3});  // kinds of goods per race (0x659654)
        for (int k = 0; k < 4; ++k) {
            Route().route_x[k] = kUnset;
            Route().route_y[k] = kUnset;
        }
    }
    layout::Trade& Route() const { return world->trades[kTrade]; }

    // A harbour or marketplace at (20, 20) with six piles round it, and the route's end at (50, 40).
    layout::Building& PutTradeBuilding(BuildingType type, std::initializer_list<std::uint32_t> amounts,
                                       std::initializer_list<Good> goods) {
        layout::Building& building = PutWorkplace(type, SettlerType::TradeShip, Job::Nothing);
        building.trade = kTrade;
        std::uint16_t number = 10;
        building.pile_ring = number;
        auto good = goods.begin();
        for (const std::uint32_t amount : amounts) {
            layout::Pile& pile = world->piles[number];
            pile = {};
            pile.good = *good++;
            pile.amount = static_cast<std::uint8_t>(amount);
            pile.art = PileKind::TradeRing;
            pile.prev = kHouse;  // the piles of the ring know their building
            pile.x = static_cast<std::uint16_t>(10 + number);
            pile.y = 24;
            pile.next = static_cast<std::uint16_t>(number == 15 ? 10 : number + 1);
            world->tiles[pile.x][pile.y].object_number = number;
            ++number;
        }
        Route().route_x[3] = 50;
        Route().route_y[3] = 40;
        return building;
    }
    void PutHarbour() {
        PutTradeBuilding(BuildingType::Harbour, {2, 8, 0, 5, 1, 0},
                         {Good::Coal, Good::Board, Good::Empty, Good::Iron, Good::Gold, Good::Empty})
            .dock_direction = 0;
        Worker().job = Job::ShipLoad;
    }
    std::uint32_t AmountNear(Good good) const {
        std::uint32_t amount = 0;
        for (std::uint32_t number = 1; number <= world->pile_high_water; ++number) {
            const layout::Pile& pile = world->piles[number];
            amount += pile.good == good && pile.art == PileKind::Dropped ? pile.amount : 0u;
        }
        return amount;
    }
};

TEST_F(TradeJobs, AShipTakesItsFullestPiles) {
    PutHarbour();
    Route().route_x[1] = 35;  // one point on the way, the others are not set
    Route().route_y[1] = 30;
    Turn();
    const layout::Settler& ship = Worker();
    EXPECT_EQ(Job::ShipSailWithCargo, ship.job);
    const auto expectCargo = [&](std::uint32_t place, Good good, std::uint32_t amount) {
        EXPECT_EQ(Value(good), ShipCargoAt(ship, place).good) << place;
        EXPECT_EQ(amount, ShipCargoAt(ship, place).amount) << place;
    };
    expectCargo(0, Good::Board, 8);
    expectCargo(1, Good::Iron, 5);
    expectCargo(2, Good::Coal, 2);
    EXPECT_EQ(0u, ShipCargoAt(ship, 3).amount);  // a Roman ship has three places
    EXPECT_EQ(1u, Amount(14));                   // the gold stays
    EXPECT_EQ(0u, Amount(11));
    EXPECT_EQ(Good::Empty, world->piles[11].good);
    EXPECT_EQ(35, ship.target_x);
    EXPECT_EQ(30, ship.target_y);
    EXPECT_EQ(50, ship.path_cache[0]);
    EXPECT_EQ(40, ship.path_cache[1]);
    EXPECT_EQ(kUnset, ship.path_cache[2]);
}

TEST_F(TradeJobs, TheRaceDecidesHowManyKindsAShipTakes) {
    world->players[kPlayer].race = Race::Asian;
    PutHarbour();
    Turn();
    EXPECT_EQ(8u, ShipCargoAt(Worker(), 0).amount);
    EXPECT_EQ(5u, ShipCargoAt(Worker(), 1).amount);
    EXPECT_EQ(0u, ShipCargoAt(Worker(), 2).amount);
    EXPECT_EQ(2u, Amount(10));
}

TEST_F(TradeJobs, WithoutGoodsTheRouteIsGivenUp) {
    PutHarbour();
    for (std::uint32_t number = 10; number <= 15; ++number) {
        world->piles[number].amount = 0;
    }
    world->piles[10].leaving = 1;
    Turn();
    EXPECT_EQ(Job::New, Worker().job);
    EXPECT_EQ(kUnset, Route().route_x[3]);
    EXPECT_EQ(0, world->piles[10].leaving);  // round the ring once: the first pile again
}

TEST_F(TradeJobs, AShipStaysWhenTheRouteLeavesItsWater) {
    PutHarbour();
    world->tiles[50][40].area = kArea + 1;
    Turn();
    EXPECT_EQ(Job::ShipLoad, Worker().job);
    EXPECT_EQ(8u, Amount(11));
}

TEST_F(TradeJobs, AShipUnloadsAndSailsBackTheSameWay) {
    PutHarbour();
    Route().route_x[1] = 35;
    Route().route_y[1] = 30;
    layout::Settler& ship = PutSettler(kWorker, SettlerType::TradeShip, kPlayer, 50, 40, Job::ShipUnload);
    ship.building = kHouse;
    AddShipCargo(ship, 0, Good::Board, 8);
    AddShipCargo(ship, 1, Good::Iron, 5);
    world->players[kPlayer].goods[Value(Good::Board)] = 8;
    world->players[kPlayer].goods[Value(Good::Iron)] = 5;
    Turn();
    EXPECT_EQ(8u, AmountNear(Good::Board));
    EXPECT_EQ(5u, AmountNear(Good::Iron));
    EXPECT_EQ(8u, Owned(Good::Board));  // (taken off the ship and counted again on the player's land)
    EXPECT_EQ(0u, ShipCargoAt(ship, 0).amount);
    EXPECT_EQ(Job::ShipSailHome, ship.job);
    EXPECT_EQ(35, ship.target_x);
    EXPECT_EQ(28, ship.path_cache[0]);  // then two tiles off the landing (30, 30), away from direction 0
    EXPECT_EQ(30, ship.path_cache[1]);
}

TEST_F(TradeJobs, GoodsUnloadedAbroadAreTheOthers) {
    PutHarbour();
    for (std::uint32_t x = 45; x < kSize; ++x) {
        for (std::uint32_t y = 0; y < kSize; ++y) {
            world->tiles[x][y].owner = kEnemy;
        }
    }
    layout::Settler& ship = PutSettler(kWorker, SettlerType::TradeShip, kPlayer, 50, 40, Job::ShipUnload);
    AddShipCargo(ship, 0, Good::Board, 8);
    world->players[kPlayer].goods[Value(Good::Board)] = 9;
    Turn();
    EXPECT_EQ(1u, Owned(Good::Board));
    EXPECT_EQ(8, world->players[kEnemy].goods[Value(Good::Board)]);
    EXPECT_EQ(Job::New, ship.job);  // it has no harbour to go back to
}

// A donkey takes one unit, some take two (Settler::second_unit).
TEST_F(TradeJobs, ADonkeyCarriesOneOrTwoUnits) {
    PutTradeBuilding(BuildingType::Marketplace, {5, 0, 0, 0, 0, 0},
                     {Good::Coal, Good::Empty, Good::Empty, Good::Empty, Good::Empty, Good::Empty});
    world->piles[10].leaving = 3;
    for (const std::uint8_t second : {0, 1}) {
        layout::Settler& donkey = PutSettler(kWorker, SettlerType::Donkey, kPlayer, 20, 24, Job::DonkeyLoad);
        donkey.building = kHouse;
        donkey.good = Good::Coal;
        donkey.second_unit = second;
        Turn();
        EXPECT_EQ(Job::DonkeyWalkToMarket, donkey.job);
        EXPECT_EQ(Value(Good::Coal), donkey.slot);
        EXPECT_EQ(50, donkey.target_x);
    }
    EXPECT_EQ(2u, Amount(10));
    EXPECT_EQ(0, world->piles[10].leaving);
    EXPECT_EQ(Good::Coal, world->piles[10].good);

    world->players[kPlayer].goods[Value(Good::Coal)] = 2;
    ASSERT_TRUE(ReachesJob(Job::DonkeyUnload));
    EXPECT_EQ(50, Worker().x);
    EXPECT_EQ(40, Worker().y);
    Turn();
    EXPECT_EQ(2u, AmountNear(Good::Coal));
    EXPECT_EQ(Job::DonkeyWalkHome, Worker().job);
    EXPECT_EQ(22, Worker().target_x);  // the marketplace's door
}

TEST_F(TradeJobs, ADonkeyWithoutAWayLeavesTheGoods) {
    PutTradeBuilding(BuildingType::Marketplace, {5, 0, 0, 0, 0, 0},
                     {Good::Coal, Good::Empty, Good::Empty, Good::Empty, Good::Empty, Good::Empty});
    world->piles[10].leaving = 1;
    world->tiles[50][40].walk_region = 2;
    PutSettler(kWorker, SettlerType::Donkey, kPlayer, 20, 24, Job::DonkeyLoad).building = kHouse;
    Turn();
    EXPECT_EQ(Job::New, Worker().job);
    EXPECT_EQ(5u, Amount(10));
    EXPECT_EQ(0, world->piles[10].leaving);
    EXPECT_EQ(kUnset, Route().route_x[3]);
}

}  // namespace
}  // namespace s3re::game

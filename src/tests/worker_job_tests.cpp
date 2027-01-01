// The workers' jobs (settlers/jobs/settler_jobs_special.cpp): the Amazons' beekeeper, mead maker and alchemist, the healer,
// the shipyard and the thief. Each runs through CGameData::UpdateSettlers, as in the game.

#include "game/enums/objects.h"
#include "game/settlers/ship_cargo.h"
#include "tests/job_world.h"

#include <gtest/gtest.h>

#include <cstdint>

namespace s3re::game {

// game/world/random.cpp
void CGameData_SeedRandom_Impl(CGameData* world, std::uint32_t seed);

namespace {

using WorkerJobs = JobWorld;
using Job = SettlerJob;

constexpr std::uint32_t kGrowing =
    2;  // a hive's stages before it can be harvested, seen from the first harvestable one

// ---------------------------------------------------------------- beekeeper

// The apiary's worker sets a hive one tile below a tree in bloom, when there is none nearby.
TEST_F(WorkerJobs, BeekeeperSetsUpAHiveBelowATree) {
    PutWorkplace(BuildingType::Apiary, SettlerType::Beekeeper, Job::BeekeeperGoIn);
    world->tiles[30][30].object = kObjectFirstTree;
    ASSERT_TRUE(ReachesJob(Job::BeekeeperWalkHome));
    EXPECT_EQ(kObjectHive, world->tiles[30][31].object);
    EXPECT_NE(0, world->tiles[30][31].flags & layout::kTileBlocked);
    EXPECT_EQ(30, Worker().x);
    EXPECT_EQ(33, Worker().y);  // it works two tiles away from the hive
    EXPECT_EQ(1, world->buildings[kHouse].production.worker_inside);
    ASSERT_TRUE(ReachesJob(Job::BeekeeperGoIn));  // with nothing to put down
    EXPECT_EQ(0u, Owned(Good::Honey));
}

TEST_F(WorkerJobs, BeekeeperKeepsHivesApart) {
    PutWorkplace(BuildingType::Apiary, SettlerType::Beekeeper, Job::BeekeeperGoIn);
    world->tiles[30][30].object = kObjectFirstTree;
    world->tiles[33][33].object = kObjectHive + kGrowing;
    EXPECT_FALSE(ReachesJob(Job::BeekeeperLeaveToPlaceHive, 500));
    world->tiles[33][33].object = kObjectNone;
    EXPECT_TRUE(ReachesJob(Job::BeekeeperLeaveToPlaceHive));
}

TEST_F(WorkerJobs, BeekeeperBringsHoneyAndLeavesTheHive) {
    layout::Building& apiary = PutWorkplace(BuildingType::Apiary, SettlerType::Beekeeper, Job::BeekeeperGoIn);
    apiary.pile_ring = PutPile(18, 22, Good::Honey, 0, PileKind::Output);
    world->tiles[30][30].object = kObjectHiveFull;
    ASSERT_TRUE(ReachesJob(Job::BeekeeperWalkHomeLoaded));
    EXPECT_EQ(kObjectHiveFull - 3, world->tiles[30][30].object);
    ASSERT_TRUE(ReachesJob(Job::BeekeeperGoInAgain));
    EXPECT_EQ(1u, Amount(apiary.pile_ring));
    EXPECT_EQ(1u, Owned(Good::Honey));
}

TEST_F(WorkerJobs, BeekeeperRestsWhileHisPileIsFull) {
    layout::Building& apiary = PutWorkplace(BuildingType::Apiary, SettlerType::Beekeeper, Job::BeekeeperGoIn);
    apiary.pile_ring = PutPile(18, 22, Good::Honey, 8, PileKind::Output);
    world->tiles[30][30].object = kObjectHiveFull;
    EXPECT_FALSE(ReachesJob(Job::BeekeeperLeaveToHarvest, 500));
    world->piles[apiary.pile_ring].amount = 7;
    EXPECT_TRUE(ReachesJob(Job::BeekeeperLeaveToHarvest));
}

// ---------------------------------------------------------------- mead maker

TEST_F(WorkerJobs, MeadTakesOneOfEachAndGoesOnWhileItCan) {
    layout::Building& meadery = PutWorkplace(BuildingType::Meadery, SettlerType::MeadMaker, Job::MeadMakerGoIn);
    meadery.piles[0] = PutPile(18, 20, Good::Water, 2, PileKind::Order);
    meadery.piles[1] = PutPile(18, 22, Good::Honey, 3, PileKind::Order);
    meadery.pile_ring = PutPile(24, 20, Good::Mead, 0, PileKind::Output);
    ASSERT_TRUE(ReachesJob(Job::MeadMakerAgain));
    EXPECT_EQ(1u, Owned(Good::Mead));
    ASSERT_TRUE(ReachesJob(Job::MeadMakerEndRound));  // the water is used up
    EXPECT_EQ(2u, Amount(meadery.pile_ring));
    EXPECT_EQ(2u, Owned(Good::Mead));
    EXPECT_EQ(1u, Owned(Good::Honey));
    EXPECT_EQ(0u, Owned(Good::Water));
    EXPECT_EQ(0, world->piles[meadery.piles[0]].leaving);
    EXPECT_FALSE(ReachesJob(Job::MeadMakerWork1, 200));
}

TEST_F(WorkerJobs, MeadStopsAtEightOnThePile) {
    layout::Building& meadery = PutWorkplace(BuildingType::Meadery, SettlerType::MeadMaker, Job::MeadMakerGoIn);
    meadery.piles[0] = PutPile(18, 20, Good::Water, 5, PileKind::Order);
    meadery.piles[1] = PutPile(18, 22, Good::Honey, 5, PileKind::Order);
    meadery.pile_ring = PutPile(24, 20, Good::Mead, 7, PileKind::Output);
    ASSERT_TRUE(ReachesJob(Job::MeadMakerEndRound));
    EXPECT_EQ(8u, Amount(meadery.pile_ring));
    EXPECT_FALSE(ReachesJob(Job::MeadMakerWork1, 200));
}

// ---------------------------------------------------------------- alchemist

// The laboratory: iron lies beside the door on the one side, gold on the other.
class Alchemist : public JobWorld {
protected:
    Alchemist() : laboratory_(PutWorkplace(BuildingType::Laboratory, SettlerType::Alchemist, Job::AlchemistGoIn)) {
        laboratory_.piles[0] = PutPile(18, 20, Good::Gems, 8, PileKind::Order);
        laboratory_.piles[1] = PutPile(18, 22, Good::Sulfur, 8, PileKind::Order);
        iron_ = PutPile(21, 22, Good::Iron, 0, PileKind::Output);
        gold_ = PutPile(23, 22, Good::Gold, 0, PileKind::Output);
    }
    layout::Building& laboratory_;
    std::uint16_t iron_ = 0;
    std::uint16_t gold_ = 0;
};

// The chances in 65536: none up to 0x3333, one up to 0xb333, two up to 0xe665, else three (0x4f85b5). The numbers after
// seed 1234 are 302, 6799 | 43752, 14572 | 25536, 29491 (world_tests.cpp): nothing, then one of each, twice.
TEST_F(Alchemist, YieldsComeFromTwoRandomNumbers) {
    CGameData_SeedRandom_Impl(world.get(), 1234);
    ASSERT_TRUE(ReachesJob(Job::AlchemistStoreNothing));
    ASSERT_TRUE(ReachesJob(Job::AlchemistTakeInput1Again));
    EXPECT_EQ(0u, Amount(iron_) + Amount(gold_));
    EXPECT_EQ(7u, Owned(Good::Gems));
    EXPECT_EQ(7u, Owned(Good::Sulfur));
    for (const std::uint32_t round : {1u, 2u}) {
        ASSERT_TRUE(ReachesJob(Job::AlchemistStoreBoth));
        ASSERT_TRUE(ReachesJob(Job::AlchemistTakeInput1Again));
        EXPECT_EQ(round, Amount(iron_));
        EXPECT_EQ(round, Amount(gold_));
    }
    EXPECT_EQ(2u, Owned(Good::Iron));
    EXPECT_EQ(2u, Owned(Good::Gold));
}

// After seed 65536 + 65000 come 64000 and 65256, both above 0xe665: three each, but a pile takes only eight.
TEST_F(Alchemist, YieldsEndAtAFullPile) {
    world->piles[iron_].amount = 7;
    world->piles[gold_].amount = 5;
    CGameData_SeedRandom_Impl(world.get(), 0x10000 + 65000);
    ASSERT_TRUE(ReachesJob(Job::AlchemistStoreBoth));
    ASSERT_TRUE(ReachesJob(Job::AlchemistEndRound));  // both piles have more than five now
    EXPECT_EQ(8u, Amount(iron_));
    EXPECT_EQ(8u, Amount(gold_));
    EXPECT_EQ(1u, Owned(Good::Iron));
    EXPECT_EQ(3u, Owned(Good::Gold));
    EXPECT_FALSE(ReachesJob(Job::AlchemistTakeInput1, 200));
}

// ---------------------------------------------------------------- healer

TEST_F(WorkerJobs, HealerCallsAWoundedSoldierAndHealsIt) {
    PutWorkplace(BuildingType::Hospital, SettlerType::Healer, Job::HealerGoIn);
    layout::Settler& patient = PutSettler(2, SettlerType::Swordsman1, kPlayer, 31, 31, Job::UnitIdle);
    patient.health = 40;
    PutSettler(3, SettlerType::Bowman1, kPlayer, 33, 30, Job::UnitIdle).health = 100;  // not wounded
    ASSERT_TRUE(ReachesJob(Job::HealerWait));
    for (int tick = 0; tick < 50 && patient.job == Job::UnitIdle; ++tick) {
        world->UpdateSettlers();
    }
    EXPECT_EQ(Job::UnitWalk, patient.job);
    EXPECT_EQ(22, patient.target_x);
    EXPECT_EQ(22, patient.target_y);
    ASSERT_TRUE(ReachesJob(Job::HealerHealed));
    EXPECT_EQ(100, patient.health);
    EXPECT_EQ(Job::UnitIdle, world->settlers[3].job);
}

TEST_F(WorkerJobs, HealerLeavesEnemiesAlone) {
    PutWorkplace(BuildingType::Hospital, SettlerType::Healer, Job::HealerGoIn);
    const layout::Settler& enemy = PutSettler(2, SettlerType::Swordsman1, kEnemy, 22, 22, Job::Nothing);
    world->settlers[2].health = 10;
    EXPECT_FALSE(ReachesJob(Job::HealerHeal, 100));
    EXPECT_EQ(10, enemy.health);
}

// (0x510470: an Amazon soldier starts with 20 less.)
TEST_F(WorkerJobs, HealerGivesAmazonsTheirOwnFullHealth) {
    world->players[kPlayer].race = Race::Amazon;
    PutWorkplace(BuildingType::Hospital, SettlerType::Healer, Job::HealerGoIn);
    PutSettler(2, SettlerType::Bowman1, kPlayer, 22, 22, Job::UnitIdle).health = 79;
    ASSERT_TRUE(ReachesJob(Job::HealerHealed));
    EXPECT_EQ(80, world->settlers[2].health);
    EXPECT_FALSE(ReachesJob(Job::HealerHeal, 50));
}

// ---------------------------------------------------------------- shipyard

// A ship of two boards and an iron: ten steps of work for each, counted by the ship; then it is launched, empty.
TEST_F(WorkerJobs, ShipyardBuildsAShipStepByStep) {
    layout::Building& yard = PutWorkplace(BuildingType::Shipyard, SettlerType::ShipyardWorker, Job::ShipyardGoIn);
    yard.dock_direction = 0;  // the water is at larger x, the ship lies two tiles the other way
    yard.piles[0] = PutPile(18, 20, Good::Board, 4, PileKind::Order);
    yard.piles[1] = PutPile(18, 22, Good::Iron, 4, PileKind::Order);
    yard.workshop.wanted[0] = 2;
    yard.workshop.wanted[1] = 1;
    yard.workshop.units_left = 3;
    yard.workshop.state = 0x30;
    layout::Settler& ship = PutSettler(2, SettlerType::TradeShip, kPlayer, 28, 30, Job::ShipBeingBuilt);
    for (const std::uint32_t unit : {1u, 2u, 3u}) {
        ASSERT_TRUE(ReachesJob(Job::ShipyardBuild));
        EXPECT_EQ(3 - unit, yard.workshop.units_left);
        if (unit < 3) {
            ASSERT_TRUE(ReachesJob(Job::ShipyardLeaveSlipway));
            EXPECT_EQ(10 * unit, ship.saved_animation);
            EXPECT_EQ(Job::ShipBeingBuilt, ship.job);
        }
    }
    EXPECT_EQ(2u, Owned(Good::Board));
    EXPECT_EQ(3u, Owned(Good::Iron));
    ASSERT_TRUE(ReachesJob(Job::ShipyardLeaveSlipway));
    EXPECT_NE(Job::ShipBeingBuilt, ship.job);
    EXPECT_EQ(0u, ship.saved_animation);
    EXPECT_EQ(0, yard.workshop.state);
    EXPECT_FALSE(ReachesJob(Job::ShipyardTakeBoard, 500));
}

// ---------------------------------------------------------------- thief

class Thief : public JobWorld {
protected:
    static constexpr std::uint16_t kHomeX = 35;

    Thief() {
        for (std::uint32_t x = 40; x < kSize; ++x) {
            for (std::uint32_t y = 0; y < kSize; ++y) {
                world->tiles[x][y].owner = kEnemy;
            }
        }
        layout::Settler& thief = PutSettler(kWorker, SettlerType::Thief, kPlayer, 38, 30, Job::ThiefChoosePile);
        thief.path_cache[0] = kHomeX;  // where it was sent from: it goes back there
        thief.path_cache[1] = 28;
    }
    std::uint32_t Claims(std::uint32_t pile) const { return world->CountOtherPileClaims(0, pile); }
};

TEST_F(Thief, TakesFromTheEnemyOnly) {
    PutPile(37, 30, Good::Gold, 3, PileKind::Dropped);
    const std::uint32_t booty = world->CreatePile(42, 30, Value(Good::Iron), 2, Value(PileKind::Dropped));
    world->players[kEnemy].goods[Value(Good::Iron)] = 2;
    Turn();
    EXPECT_EQ(Job::UnitWalk, Worker().job);
    EXPECT_EQ(42, Worker().target_x);
    EXPECT_EQ(1u, Claims(booty));

    ASSERT_TRUE(ReachesJob(Job::ThiefSteal));
    Turn();
    EXPECT_EQ(Value(Good::Iron), Worker().slot);
    EXPECT_EQ(1u, Amount(booty));
    EXPECT_EQ(1u, Owned(Good::Iron));
    EXPECT_EQ(1, world->players[kEnemy].goods[Value(Good::Iron)]);
    EXPECT_EQ(0u, Claims(booty));

    ASSERT_TRUE(ReachesJob(Job::ThiefReturned));
    EXPECT_EQ(kHomeX, Worker().x);
}

TEST_F(Thief, LeavesAPileThatOthersHaveClaimed) {
    const std::uint32_t booty = world->CreatePile(42, 30, Value(Good::Iron), 1, Value(PileKind::Dropped));
    PutSettler(2, SettlerType::Thief, kPlayer, 39, 20, Job::UnitWalk);
    world->AddPileClaim(2, booty);
    Turn();
    EXPECT_EQ(Job::UnitWalk, Worker().job);
    EXPECT_EQ(38, Worker().target_x);  // it stays
}

TEST_F(Thief, PutsItsBootyDown) {
    layout::Settler& thief = Worker();
    thief.job = Job::ThiefReturned;
    thief.slot = Value(Good::Iron);
    world->players[kPlayer].goods[Value(Good::Iron)] = 1;
    Turn();
    EXPECT_EQ(0, thief.slot);
    EXPECT_EQ(Job::UnitIdle, thief.job);
    EXPECT_LT(thief.direction, 6u);
    EXPECT_EQ(1u, Owned(Good::Iron));  // now on the ground
    const layout::Pile& pile = world->piles[1];
    EXPECT_EQ(Good::Iron, pile.good);
    EXPECT_EQ(PileKind::Dropped, pile.art);
    EXPECT_EQ(1, pile.amount);
}

}  // namespace
}  // namespace s3re::game

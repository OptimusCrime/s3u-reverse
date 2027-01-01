// The workshops' and the rice farmer's jobs (settlers/jobs/settler_jobs_metal.cpp, settler_jobs_drinks.cpp) and the ships' way
// across the water (settlers/settler_walk.cpp).

#include "game/enums/objects.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "tests/job_world.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {
namespace {

using WorkshopJobs = JobWorld;
using Job = SettlerJob;

// ---------------------------------------------------------------- charcoal burner

TEST_F(WorkshopJobs, CharcoalTakesFiveBoards) {
    layout::Building& burner =
        PutWorkplace(BuildingType::CharcoalBurner, SettlerType::CharcoalBurner, Job::CharcoalBurnerGoIn);
    burner.piles[0] = PutPile(18, 20, Good::Board, 8, PileKind::Order);
    burner.pile_ring = PutPile(24, 20, Good::Coal, 0, PileKind::Output);
    ASSERT_TRUE(ReachesJob(Job::CharcoalBurnerEndRound));
    EXPECT_EQ(3u, Amount(burner.piles[0]));
    EXPECT_EQ(1u, Amount(burner.pile_ring));
    EXPECT_EQ(3u, Owned(Good::Board));
    EXPECT_EQ(1u, Owned(Good::Coal));
    EXPECT_EQ(0, world->piles[burner.piles[0]].leaving);
    EXPECT_FALSE(ReachesJob(Job::CharcoalBurnerTakeBoard1, 200));  // three are not enough
    world->piles[burner.piles[0]].amount = 5;
    EXPECT_TRUE(ReachesJob(Job::CharcoalBurnerTakeBoard1));
}

// ---------------------------------------------------------------- gold smelter

// A bar of gold counts one point for an Egyptian and two for everybody else (0x4ee4ff).
TEST_F(WorkshopJobs, GoldCountsPointsByRace) {
    for (const Race race : {Race::Egyptian, Race::Roman}) {
        world->players[kPlayer].race = race;
        g_playerInfo[kPlayer].stats.points = 10;
        layout::Building& smelter = PutWorkplace(BuildingType::GoldSmelter, SettlerType::Smelter, Job::GoldSmelterGoIn);
        smelter.piles[0] = PutPile(18, 20, Good::Coal, 1, PileKind::Order);
        smelter.piles[1] = PutPile(18, 22, Good::GoldOre, 1, PileKind::Order);
        smelter.pile_ring = PutPile(24, 20, Good::Gold, 0, PileKind::Output);
        ASSERT_TRUE(ReachesJob(Job::GoldSmelterEndRound));
        EXPECT_EQ(1u, Amount(smelter.pile_ring));
        EXPECT_EQ(race == Race::Egyptian ? 11 : 12, g_playerInfo[kPlayer].stats.points);
        for (const std::uint32_t pile : {smelter.piles[0], smelter.piles[1], smelter.pile_ring}) {
            world->tiles[world->piles[pile].x][world->piles[pile].y].object_number = 0;
        }
    }
    g_playerInfo[kPlayer].stats.points = 0;
}

// ---------------------------------------------------------------- toolsmith

// Every tool has its pile, on the door's tile and the six around it.
class Toolsmith : public JobWorld {
protected:
    Toolsmith() : smithy_(PutWorkplace(BuildingType::Toolsmith, SettlerType::Smith, Job::ToolsmithGoIn)) {
        smithy_.piles[0] = PutPile(18, 20, Good::Coal, 8, PileKind::Order);
        smithy_.piles[1] = PutPile(18, 22, Good::Iron, 8, PileKind::Order);
        hammers_ = PutPile(22, 22, Good::Hammer, 0, PileKind::Output);
        PutPile(21, 22, Good::Shovel, 0, PileKind::Output);
        PutPile(23, 22, Good::Axe, 0, PileKind::Output);
        PutPile(21, 21, Good::Pickaxe, 0, PileKind::Output);
        saws_ = PutPile(23, 23, Good::Saw, 0, PileKind::Output);
        PutPile(22, 21, Good::FishingRod, 0, PileKind::Output);
        scythes_ = PutPile(22, 23, Good::Scythe, 0, PileKind::Output);
    }
    layout::Area& Area() const { return world->areas[kArea]; }
    // Makes one more tool.
    testing::AssertionResult Forge() {
        const std::uint32_t before = Owned(Good::Iron);
        for (int tick = 0; tick < 500; ++tick) {
            const bool forging = Worker().job == Job::ToolsmithToolDone;
            world->UpdateSettlers();
            if (forging && Worker().job != Job::ToolsmithToolDone) {
                return testing::AssertionSuccess();
            }
        }
        return testing::AssertionFailure() << "no tool, iron " << before << ", job " << Value(Worker().job);
    }

    layout::Building& smithy_;
    std::uint16_t hammers_ = 0;
    std::uint16_t saws_ = 0;
    std::uint16_t scythes_ = 0;
};

TEST_F(Toolsmith, OrderedToolsComeFirstAndDontCountAsShares) {
    Area().goods_ordered[Value(Good::Scythe)] = 2;
    Area().goods_share[Value(Good::Hammer)] = 1;
    ASSERT_TRUE(Forge());
    ASSERT_TRUE(Forge());
    EXPECT_EQ(2u, Amount(scythes_));
    EXPECT_EQ(0u, Amount(hammers_));
    EXPECT_EQ(0, Area().goods_ordered[Value(Good::Scythe)]);
    EXPECT_EQ(0, Area().goods_made[Value(Good::Scythe)]);
    ASSERT_TRUE(Forge());
    EXPECT_EQ(1u, Amount(hammers_));
    EXPECT_EQ(1, Area().goods_made[Value(Good::Hammer)]);
}

// The lowest (256 * made + 128) / share is next (0x4efcb1): with shares of one and two, hammer 128 and saw 64 at first, then
// saw 192, 320, 448 after each saw and hammer 384, 640: saw, hammer, saw, saw, hammer, saw.
TEST_F(Toolsmith, SharesAreKept) {
    Area().goods_share[Value(Good::Hammer)] = 1;
    Area().goods_share[Value(Good::Saw)] = 2;
    const std::uint32_t expectedSaws[] = {1, 1, 2, 3, 3, 4};
    for (std::uint32_t round = 0; round < 6; ++round) {
        ASSERT_TRUE(Forge());
        EXPECT_EQ(expectedSaws[round], Amount(saws_)) << round;
        EXPECT_EQ(round + 1 - expectedSaws[round], Amount(hammers_)) << round;
    }
    EXPECT_EQ(2u, Owned(Good::Coal));
    EXPECT_EQ(2u, Owned(Good::Iron));
}

TEST_F(Toolsmith, RestsWithoutWishesOrWithEightToolsAtTheDoor) {
    EXPECT_FALSE(ReachesJob(Job::ToolsmithTakeCoal, 200));
    Area().goods_ordered[Value(Good::Hammer)] = 1;
    world->piles[scythes_].amount = 4;
    world->piles[saws_].amount = 4;
    EXPECT_FALSE(ReachesJob(Job::ToolsmithTakeCoal, 200));
    world->piles[saws_].amount = 3;
    EXPECT_TRUE(ReachesJob(Job::ToolsmithTakeCoal));
}

// ---------------------------------------------------------------- rice farmer

class RiceFarmer : public JobWorld {
protected:
    RiceFarmer() : farm_(PutWorkplace(BuildingType::RiceFarm, SettlerType::RiceFarmer, Job::RiceFarmerGoIn)) {
        farm_.pile_ring = PutPile(18, 22, Good::Rice, 0, PileKind::Output);
        SetTable(g_terrainCost, kTerrainSwampyGrass, {9});
        SetTable(g_terrainSpeed, kTerrainSwampyGrass, {9});
    }
    layout::Building& farm_;
};

TEST_F(RiceFarmer, PlantsAtASwampsEdgeOnly) {
    EXPECT_FALSE(ReachesJob(Job::RiceFarmerLeaveToPlant, 500));
    world->tiles[31][30].terrain = kTerrainSwampyGrass;
    ASSERT_TRUE(ReachesJob(Job::RiceFarmerWalkHome, 20000));
    EXPECT_EQ(kObjectRicePlanted, world->tiles[31][30].object);
    EXPECT_EQ(kTerrainSwampyGrass, world->tiles[31][30].terrain);  // no field is made of it
    EXPECT_TRUE(ReachesJob(Job::RiceFarmerBackIn));
}

TEST_F(RiceFarmer, GoesHomeWhenThePlaceWasTaken) {
    world->tiles[31][30].terrain = kTerrainSwampyGrass;
    ASSERT_TRUE(ReachesJob(Job::RiceFarmerWalkToPlant, 20000));
    world->tiles[31][30].object = kObjectFirstTree;
    ASSERT_TRUE(ReachesJob(Job::RiceFarmerWalkHome));
    EXPECT_EQ(kObjectFirstTree, world->tiles[31][30].object);
}

TEST_F(RiceFarmer, HarvestsRipeRice) {
    world->tiles[30][30].object = kObjectRiceRipeFirst - 1;
    EXPECT_FALSE(ReachesJob(Job::RiceFarmerLeaveToHarvest, 500));
    world->tiles[30][30].object = kObjectRiceRipeLast;
    ASSERT_TRUE(ReachesJob(Job::RiceFarmerWalkHomeLoaded, 20000));
    EXPECT_EQ(kObjectRiceDone, world->tiles[30][30].object);
    ASSERT_TRUE(ReachesJob(Job::RiceFarmerGoInAgain));
    EXPECT_EQ(1u, Amount(farm_.pile_ring));
    EXPECT_EQ(1u, Owned(Good::Rice));
}

// ---------------------------------------------------------------- ferries

class Ferries : public JobWorld {
protected:
    Ferries() {
        for (std::uint32_t x = 0; x < kSize; ++x) {
            for (std::uint32_t y = 0; y < kSize; ++y) {
                world->tiles[x][y].terrain = kWater;
            }
        }
    }
    void Sail(std::uint32_t x, std::uint32_t y, std::uint32_t toX, std::uint32_t toY) {
        PutSettler(kWorker, SettlerType::Ferry, kPlayer, x, y, Job::UnitWalk);
        world->SetSettlerTarget(kWorker, toX, toY);
    }
};

TEST_F(Ferries, ReachTheirGoal) {
    Sail(10, 12, 30, 24);
    ASSERT_TRUE(ReachesJob(Job::UnitIdle));
    EXPECT_EQ(30, Worker().x);
    EXPECT_EQ(24, Worker().y);
    EXPECT_EQ(0, world->tiles[10][12].settler);
}

// A direction is closed when another ship is within seven rings that way, and the way back is never taken at once
// (CGameData::WalkSettler 0x500860): a ferry straight before one at anchor circles there and never pushes it aside.
TEST_F(Ferries, KeepAwayFromAShipAhead) {
    const layout::Settler& other = PutSettler(2, SettlerType::Ferry, kPlayer, 30, 30, Job::UnitIdle);
    Sail(12, 30, 50, 30);
    for (int tick = 0; tick < 2000; ++tick) {
        world->UpdateSettlers();
        ASSERT_LE(Worker().x, 24);  // its seventh ring, and a step to the side
    }
    EXPECT_GE(Worker().x, 23);
    EXPECT_EQ(30, other.x);
    EXPECT_EQ(30, other.y);
    for (std::uint32_t x = 0; x < kSize; ++x) {  // the ways closed for the search are open again
        for (std::uint32_t y = 0; y < kSize; ++y) {
            ASSERT_EQ(kArea, world->tiles[x][y].area) << x << ", " << y;
        }
    }
}

// Each search without a way adds 8 to ship_walk; from 248 on the ship gives up, so after 31 of them.
TEST_F(Ferries, GiveUpWhenThereIsNoWay) {
    Sail(10, 12, 30, 24);
    world->tiles[30][24].area = kArea + 1;
    int waits = 0;
    while (Worker().job == Job::UnitWalk && waits < 100) {
        Turn();
        ++waits;
    }
    EXPECT_EQ(31, waits);
    EXPECT_EQ(Job::UnitIdle, Worker().job);
    EXPECT_EQ(10, Worker().x);
}

}  // namespace
}  // namespace s3re::game

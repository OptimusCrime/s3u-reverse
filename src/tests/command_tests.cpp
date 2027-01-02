// Commands of a player that no recorded game has (logic/commands/execute_commands*.cpp; their contents: re/execute_commands.md).

#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/job_ids.h"
#include "game/enums/races.h"
#include "game/enums/settler_types.h"
#include "game/enums/terrain.h"
#include "game/globals.h"
#include "game/logic/commands/execute_commands.h"
#include "game/logic/logic_thread_layout.h"
#include "game/tables.h"
#include "tests/game_tables.h"
#include "tests/job_world.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <utility>

namespace s3re::game {
namespace {

using commands::FrameLocals;
using Job = SettlerJob;

constexpr std::uint8_t kWholeCommand = 4;  // the contents start here

// The country of the jobs' tests, lent to a logic thread.
class Commands : public JobWorld {
protected:
    Commands() { thread.world.reset(world.get()); }
    ~Commands() noexcept override { static_cast<void>(thread.world.release()); }

    void Give(void (&command)(commands::Run&), std::initializer_list<std::uint8_t> contents) {
        frame = {};
        std::copy(contents.begin(), contents.end(), frame.message.bytes + kWholeCommand);
        commands::Run run{&thread, &frame};
        command(run);
    }

    CLogicThread thread;
    FrameLocals frame{};
};

// ---------------------------------------------------------------- unloading a ferry

class UnloadingAFerry : public Commands {
protected:
    static constexpr std::uint32_t kFerry = 1;

    // A ferry with two passengers at (30, 30), the coast at x = 30 + `distance`.
    explicit UnloadingAFerry(std::uint32_t distance = 8) {
        for (std::uint32_t x = 0; x < 30 + distance; ++x) {
            for (std::uint32_t y = 0; y < kSize; ++y) {
                world->tiles[x][y].terrain = kTerrainWater5;
            }
        }
        for (std::uint32_t y = 0; y < kSize; ++y) {
            world->tiles[30 + distance][y].terrain = kTerrainShore;
        }
        layout::Settler& ferry = PutSettler(kFerry, SettlerType::Ferry, kPlayer, 30, 30, Job::UnitIdle);
        for (const std::uint32_t number : {2u, 3u}) {
            layout::Settler& passenger = PutSettler(number, SettlerType::Swordsman1, kPlayer, 30, 30, Job::OnBoard);
            passenger.next = ferry.next;
            ferry.next = static_cast<std::uint16_t>(number);
            ++ferry.passengers;
        }
        world->tiles[30][30].settler = kFerry;
    }
};

TEST_F(UnloadingAFerry, AtACoastWithinEightTiles) {
    Give(commands::UnloadShip, {kPlayer, 0, kFerry});
    EXPECT_EQ(0, world->settlers[kFerry].passengers);
    EXPECT_EQ(0, world->settlers[kFerry].next);
    EXPECT_EQ(1u, world->settlers[kFerry].direction);  // of the two directions that reach it, the last one: (1, 1)
    for (const std::uint32_t number : {2u, 3u}) {
        const layout::Settler& passenger = world->settlers[number];
        EXPECT_EQ(Job::New, passenger.job);
        EXPECT_EQ(number, world->tiles[passenger.x][passenger.y].settler);
        EXPECT_GE(passenger.x, 38);
    }
}

TEST_F(UnloadingAFerry, NotByOthersNorFarFromTheCoast) {
    Give(commands::UnloadShip, {kEnemy, 0, kFerry});
    EXPECT_EQ(2, world->settlers[kFerry].passengers);
    for (std::uint32_t y = 0; y < kSize; ++y) {
        world->tiles[38][y].terrain = kTerrainWater5;
        world->tiles[39][y].terrain = kTerrainShore;
    }
    Give(commands::UnloadShip, {kPlayer, 0, kFerry});
    EXPECT_EQ(2, world->settlers[kFerry].passengers);
    EXPECT_EQ(Job::OnBoard, world->settlers[2].job);
}

// ---------------------------------------------------------------- units

TEST_F(Commands, HoldPositionStopsSoldiersWhoWalk) {
    PutSettler(1, SettlerType::Swordsman1, kPlayer, 10, 10, Job::UnitWalk).target_x = 40;
    PutSettler(2, SettlerType::Bowman1, kPlayer, 12, 10, Job::UnitFighting).target_x = 40;
    PutSettler(3, SettlerType::Thief, kPlayer, 14, 10, Job::UnitWalk).target_x = 40;
    PutSettler(4, SettlerType::Swordsman1, kPlayer, 16, 10, Job::UnitWalk).target_x = 40;
    constexpr std::uint8_t kGroup = 4;
    for (std::uint16_t k = 0; k < 3; ++k) {
        world->active_settlers[kPlayer][kGroup][k] = static_cast<std::uint16_t>(k + 1);
    }
    world->active_settler_counts[kPlayer][kGroup] = 3;
    Give(commands::HoldPosition, {kPlayer, kGroup});
    EXPECT_EQ(10, world->settlers[1].target_x);
    EXPECT_NE(0, world->settlers[1].flags & layout::kSettlerNoFight);
    for (const std::uint32_t number : {2u, 3u, 4u}) {  // one fights, one is no soldier, one isn't in the group
        EXPECT_EQ(40, world->settlers[number].target_x) << number;
        EXPECT_EQ(0, world->settlers[number].flags & layout::kSettlerNoFight) << number;
    }
}

// Level 1 costs the price only; level 2 also needs both other kinds at level 1; there is no third to buy.
TEST_F(Commands, SoldiersArePromotedForMana) {
    layout::Player& player = world->players[kPlayer];
    player.promotion_cost = 10;
    player.mana_total = 9;
    Give(commands::PromoteSoldiers, {kPlayer, 2});
    EXPECT_EQ(0, player.soldier_levels[1]);
    player.mana_total = 200;
    Give(commands::PromoteSoldiers, {kPlayer, 2});
    EXPECT_EQ(1, player.soldier_levels[1]);
    EXPECT_EQ(190, player.mana_total);
    EXPECT_EQ(20, player.promotion_cost);
    Give(commands::PromoteSoldiers, {kPlayer, 2});
    EXPECT_EQ(1, player.soldier_levels[1]);
    Give(commands::PromoteSoldiers, {kPlayer, 1});  // 20
    Give(commands::PromoteSoldiers, {kPlayer, 3});  // 30
    Give(commands::PromoteSoldiers, {kPlayer, 2});  // 50
    EXPECT_EQ(2, player.soldier_levels[1]);
    EXPECT_EQ(90, player.mana_total);
    Give(commands::PromoteSoldiers, {kPlayer, 2});
    EXPECT_EQ(2, player.soldier_levels[1]);
    EXPECT_EQ(90, player.mana_total);
}

// The original takes 2 from the distance before it compares it with the range, without a sign: 0 and 1 become huge
// (0x53888e).
TEST_F(Commands, APriestCastsNeitherTooFarNorRightBesideHim) {
    constexpr int kSpell = 7;
    constexpr int kPriest = 1;
    SetTable(g_raceSpells, 0, {kSpell});
    SetTable(g_spellCastRange, kSpell, {10});
    world->players[kPlayer].race = Race::Roman;
    PutSettler(kPriest, SettlerType::Mage, kPlayer, 30, 30, Job::UnitIdle);
    const auto castsAt = [&](int x) {
        world->timers[1].type = layout::TimerType::Free;
        world->timers[2].type = layout::TimerType::Free;
        Give(commands::CastSpell, {kPlayer, 0, 0, static_cast<std::uint8_t>(x), 0, 30, 0, kPriest});
        return world->timers[2].type == layout::TimerType::Spell;
    };
    EXPECT_FALSE(castsAt(30));
    EXPECT_FALSE(castsAt(31));
    EXPECT_TRUE(castsAt(32));
    EXPECT_TRUE(castsAt(41));
    EXPECT_FALSE(castsAt(42));
}

TEST_F(Commands, ACatapultIsLoadedFromTheWorkshopsNearby) {
    PutSettler(1, SettlerType::Catapult, kPlayer, 30, 30, Job::UnitIdle).ammunition = 1;
    layout::Building& workshop =
        PutWorkplace(BuildingType::CatapultWorkshop, SettlerType::Smith, Job::Nothing);  // 10 tiles away
    PutSettler(1, SettlerType::Catapult, kPlayer, 30, 30, Job::UnitIdle).ammunition = 1;
    workshop.ammunition = 2;
    Give(commands::LoadAmmunition, {kEnemy, 0, 1});
    EXPECT_EQ(2, workshop.ammunition);
    Give(commands::LoadAmmunition, {kPlayer, 0, 1});
    EXPECT_EQ(0, workshop.ammunition);
    EXPECT_EQ(3, world->settlers[1].ammunition);
}

// ---------------------------------------------------------------- goods

TEST_F(Commands, GoodsPriorityStaysWithin0And20) {
    std::uint8_t& ordered = world->areas[kArea].goods_ordered[Value(Good::Hammer)];
    const std::uint8_t hammer = Value(Good::Hammer);
    const auto change = [&](std::uint8_t up, std::uint8_t player) {
        Give(commands::ChangeGoodsPriority, {hammer, up, player, 0, kArea});
    };
    change(0, kPlayer);
    EXPECT_EQ(0, ordered);
    change(1, kEnemy);
    EXPECT_EQ(0, ordered);
    for (int k = 0; k < 25; ++k) {
        change(1, kPlayer);
    }
    EXPECT_EQ(20, ordered);
    change(0, kPlayer);
    EXPECT_EQ(19, ordered);
}

TEST_F(Commands, AStorehouseChangesItsEmptyPiles) {
    layout::Building& store = PutWorkplace(BuildingType::Storehouse, SettlerType::Carrier, Job::Nothing);
    constexpr std::pair<int, int> kPiles[] = {{-2, 0}, {2, 0}, {-2, -2}, {2, 2}, {0, -2}, {0, 2}};
    std::uint16_t numbers[6] = {};
    for (std::size_t k = 0; k < 6; ++k) {
        numbers[k] =
            PutPile(static_cast<std::uint32_t>(20 + kPiles[k].first), static_cast<std::uint32_t>(20 + kPiles[k].second),
                    Good::Log, k == 3 ? 1 : 0, PileKind::Output);
    }
    Give(commands::SetStorehouseGoods, {0, kHouse, kEnemy, Value(Good::Stone)});
    EXPECT_EQ(Good::Log, world->piles[numbers[0]].good);
    Give(commands::SetStorehouseGoods, {0, kHouse, kPlayer, Value(Good::Stone)});
    EXPECT_EQ(Value(Good::Stone), store.pile_ring);
    for (std::size_t k = 0; k < 6; ++k) {
        EXPECT_EQ(k == 3 ? Good::Log : Good::Stone, world->piles[numbers[k]].good) << k;
    }
}

}  // namespace
}  // namespace s3re::game

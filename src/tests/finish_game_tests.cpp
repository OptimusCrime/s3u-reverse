// The end of a game: every player's score and place in the statistics (CLogicThread::FinishGame 0x53e720).

#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/world.h"
#include "tests/empty_world.h"

#include <gtest/gtest.h>

#include <cstdint>

namespace s3re::game {
namespace {

class EndOfGame : public testing::Test {
protected:
    EndOfGame() {
        thread.world.reset(world.get());
        for (PlayerInfo& info : g_playerInfo) {
            info.rank = 0;
            info.stats = {};
        }
    }
    ~EndOfGame() noexcept override { static_cast<void>(thread.world.release()); }

    void Player(std::uint32_t player, std::int32_t offerings) {
        world->players[player].active = 1;
        g_playerInfo[player].stats.offerings = offerings;
    }

    World world = EmptyWorld();
    framework::CWindowedApp app{nullptr, "", 0};  // (it is told that the game is over)
    CLogicThread thread;
};

TEST_F(EndOfGame, TheScoreCountsKillsFiveTimesAndPeopleTwice) {
    Player(0, 1);
    PlayerStatistics& stats = g_playerInfo[0].stats;
    stats.kills = 1000;
    stats.soldiers_trained = 100;
    stats.houses_left = 10;
    stats.materials_used = 2;
    stats.ore_found = 3;
    stats.meals = 4;
    stats.points = 7;
    thread.FinishGame();
    EXPECT_EQ(5 * 1000 + 2 * 100 + 2 * 10 + 1 + 2 + 3 + 4 + 7, stats.score);
    EXPECT_EQ(3, stats.points);  // halved afterwards

    stats.kills = 0;
    thread.FinishGame();  // only once
    EXPECT_EQ(5237, stats.score);
}

TEST_F(EndOfGame, OfEqualScoresTheLaterPlayerIsAhead) {
    Player(0, 50);
    Player(2, 80);
    Player(3, 50);
    Player(5, 0);
    g_playerInfo[1].stats.offerings = 999;  // doesn't play
    thread.FinishGame();
    EXPECT_EQ(1, g_playerInfo[2].rank);
    EXPECT_EQ(2, g_playerInfo[3].rank);
    EXPECT_EQ(3, g_playerInfo[0].rank);
    EXPECT_EQ(4, g_playerInfo[5].rank);
    EXPECT_EQ(0, g_playerInfo[1].rank);
}

}  // namespace
}  // namespace s3re::game

// The cheat keys (logic/events/events_keys.cpp, 0x5262a7): F8 makes a single map one of a campaign's missions by the
// map's name, with Shift it wins the mission.

#include "game/globals.h"
#include "tests/player_input.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>

namespace s3re::game {
namespace {

constexpr std::uint8_t kF7 = 0x76;
constexpr std::uint8_t kF8 = 0x77;

class CheatKeys : public PlayerInput {
protected:
    CheatKeys() {
        g_cheatMode = 1;
        g_campaignMission = 0;
        g_uiCellSize = 3;
        thread.message_count = 20;
        thread.ClearMessages();
    }
    ~CheatKeys() noexcept override {
        g_cheatMode = 0;
        g_campaignMission = 0;
    }

    // The mission F8 finds for a map of this name.
    std::int32_t MissionOf(const std::string& map) {
        g_campaignMission = 0;
        g_gameSettings->map_name = map;
        Key(kF8);
        return g_campaignMission;
    }
};

TEST_F(CheatKeys, TheMapsNameSaysWhichMissionItIs) {
    // missions 25 to 48: three campaigns of eight, one digit
    EXPECT_EQ(24 + 3, MissionOf("Single_r30.map"));
    EXPECT_EQ(32 + 8, MissionOf("Single_e80.map"));
    EXPECT_EQ(40 + 1, MissionOf("Single_j10.map"));
    // 49 to 72: the Amazons' two campaigns of twelve, two digits
    EXPECT_EQ(48 + 12, MissionOf("Single_Z12.map"));
    EXPECT_EQ(60 + 2, MissionOf("Single_G02.map"));
    for (const char* const other : {"Single_x10.map", "single_r30.map", "Single_r3a.map", "Single_r30.m", "Map"}) {
        EXPECT_EQ(0, MissionOf(other)) << other;
    }
}

TEST_F(CheatKeys, ShiftWinsAMission) {
    g_gameOutcome = -1;
    Key(kF8, kShift);
    EXPECT_EQ(-1, g_gameOutcome);  // no mission
    g_campaignMission = 5;
    Key(kF8, kShift);
    EXPECT_EQ(1, g_gameOutcome);
}

TEST_F(CheatKeys, F7EndsTheCheating) {
    Key(kF7);
    EXPECT_EQ(0, g_cheatMode);
    EXPECT_EQ(0, MissionOf("Single_r30.map"));
}

}  // namespace
}  // namespace s3re::game

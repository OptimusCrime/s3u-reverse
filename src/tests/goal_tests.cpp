// What a game asks of the player: a map's victory conditions, the seven goods of the "new game objectives", and the
// tutorial's steps and texts.

#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/tables.h"
#include "game/world.h"
#include "tests/game_tables.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace s3re::game {
namespace {

constexpr std::int32_t kUndecided = -1;
constexpr std::int32_t kLost = 0;
constexpr std::int32_t kWon = 1;
constexpr std::int32_t kDrawn = 2;

// A game without a campaign; player 0 plays here, every player has a colour and a team of their own.
class Goals : public testing::Test {
protected:
    Goals() {
        thread.world = std::make_unique<CGameData>();
        world().map_size = 64;
        world().local_player = 0;
        for (std::uint32_t player = 0; player < layout::kPlayers; ++player) {
            world().players[player].active = 1;
            world().players[player].team = static_cast<std::uint8_t>(player);
            g_playerColourIndex[player] = static_cast<std::uint16_t>(player);
        }
        for (layout::VictoryBuilding& entry : goals().buildings) {
            entry.player = -1;  // unused
        }
        g_campaignMission = 0;
        g_gameTick = 0;
    }
    ~Goals() noexcept override { g_gameTick = 0; }

    CGameData& world() const { return *thread.world; }
    layout::VictoryConditions& goals() const { return world().victory_conditions; }

    layout::Building& Build(BuildingType type, std::uint8_t owner) {
        layout::Building& building = world().buildings[++world().building_high_water];
        building = {};
        building.owner = owner;
        building.art = type;
        return building;
    }
    void Towers(std::uint32_t players) {
        for (std::uint32_t player = 0; player < players; ++player) {
            Build(BuildingType::SmallTower, static_cast<std::uint8_t>(player));
        }
    }

    CLogicThread thread;
};

// --- victory conditions (0x5145c0)

TEST_F(Goals, WithoutAConditionTheLastTeamWins) {
    Towers(2);
    EXPECT_EQ(kUndecided, thread.CheckVictoryConditions());
    world().players[1].team = 0;  // an ally
    EXPECT_EQ(kWon, thread.CheckVictoryConditions());
    world().buildings[1].owner = 0xff;  // ours is gone
    EXPECT_EQ(kLost, thread.CheckVictoryConditions());
}

TEST_F(Goals, AMarkedPlayerIsNamedByColour) {
    Towers(3);
    goals().destroy_players = 1;
    goals().player_to_destroy[5] = 1;
    g_playerColourIndex[1] = 5;
    g_playerColourIndex[5] = 1;
    EXPECT_EQ(kUndecided, thread.CheckVictoryConditions());
    world().buildings[2].owner = 0xff;                 // player 1's tower
    EXPECT_EQ(kWon, thread.CheckVictoryConditions());  // though player 2 is still there
}

TEST_F(Goals, AListedBuildingMustGo) {
    Towers(2);
    goals().destroy_buildings = 1;
    goals().buildings[9] = {1, static_cast<std::int8_t>(BuildingType::Harbour)};
    layout::Building& harbour = Build(BuildingType::Harbour, 1);
    EXPECT_EQ(kUndecided, thread.CheckVictoryConditions());
    harbour.owner = 2;  // somebody else's doesn't count
    EXPECT_EQ(kWon, thread.CheckVictoryConditions());
    harbour.owner = 1;
    world().players[1].active = 0;  // nor does the one of a player who isn't there
    EXPECT_EQ(kWon, thread.CheckVictoryConditions());
}

TEST_F(Goals, APlaceMustBeTheLocalPlayers) {
    Towers(2);
    goals().hold_places = 1;
    goals().places[4] = {1, 12, 34};
    world().tiles[12][34].owner = 1;
    EXPECT_EQ(kUndecided, thread.CheckVictoryConditions());
    world().tiles[12][34].owner = 0;
    EXPECT_EQ(kWon, thread.CheckVictoryConditions());
}

TEST_F(Goals, AProtectedPlayerMustLastTheirTime) {
    Towers(2);
    goals().protect_players = 1;
    goals().protect_minutes[1] = 10;
    g_gameTick = 9374;  // 10 minutes are 9375 ticks of 64 ms
    EXPECT_EQ(kUndecided, thread.CheckVictoryConditions());
    g_gameTick = 9375;
    EXPECT_EQ(kWon, thread.CheckVictoryConditions());
    world().buildings[2].owner = 0xff;
    EXPECT_EQ(kLost, thread.CheckVictoryConditions());
}

TEST_F(Goals, GoodsAreCountedOverAllOwnAreas) {
    Towers(2);
    goals().collect_goods = 1;
    goals().goods[2] = {10, static_cast<std::int8_t>(Good::Gold)};
    world().area_high_water = 3;
    for (std::uint16_t area = 1; area <= 3; ++area) {
        world().areas[area].player = area == 3 ? 1 : 0;  // the third is the enemy's
        world().areas[area].piles_by_goods[static_cast<std::size_t>(Good::Gold)] = area;
        world().piles[area].amount = 5;
        world().piles[area].next = 0;
    }
    EXPECT_EQ(kWon, thread.CheckVictoryConditions());
    world().piles[2].amount = 4;
    EXPECT_EQ(kUndecided, thread.CheckVictoryConditions());
    world().piles[2].next = 4;  // another pile in the same area
    world().piles[4].amount = 1;
    world().piles[4].next = 0;
    EXPECT_EQ(kWon, thread.CheckVictoryConditions());
}

// --- the new game objectives (0x4ffc80)

TEST_F(Goals, TheTeamWithMoreObjectivesWins) {
    for (std::uint8_t k = 0; k < 7; ++k) {
        world().objectives[k] = static_cast<std::uint8_t>(k + 1);
    }
    world().players[1].team = 0;  // an ally, whose goods count for us
    world().players[0].goods[1] = 3;
    world().players[1].goods[1] = 3;
    world().players[2].goods[1] = 5;
    EXPECT_EQ(static_cast<std::uint32_t>(kWon), world().DecideNgoOutcome());  // the other six are even
    world().players[2].goods[2] = 1;
    EXPECT_EQ(static_cast<std::uint32_t>(kDrawn), world().DecideNgoOutcome());
    world().players[3].goods[3] = 100;  // only how many objectives counts, not how much
    EXPECT_EQ(static_cast<std::uint32_t>(kLost), world().DecideNgoOutcome());
    world().players[3].active = 0;
    EXPECT_EQ(static_cast<std::uint32_t>(kDrawn), world().DecideNgoOutcome());
}

// --- the tutorial

class Tutorial : public Goals {
protected:
    Tutorial() {
        std::strcpy(file_ + kHello, "Hello");
        texts_.textsPerLanguage = 1;
        texts_.offsets[0] = kHello;  // the only text
        graphics_.textTables[0] = &texts_;
        graphics_.views[0] = reinterpret_cast<std::uint8_t*>(file_);
        before_ = g_gfxData.get();
        g_gfxData = &graphics_;
        thread.message_count = 20;
    }
    ~Tutorial() noexcept override {
        g_gfxData = before_;
        graphics_.views[0] = nullptr;  // (nothing to unmap)
    }

    struct Line {
        std::u16string text;
        std::int32_t kind;
        bool operator==(const Line&) const = default;
    };
    // The lines shown, the first (the last place of the ring) first.
    std::vector<Line> Lines() {
        std::vector<Line> lines;
        for (std::int32_t at = thread.message_count - 1; at > thread.message_index; --at) {
            lines.push_back({thread.messages[at].text, thread.messages[at].kind});
        }
        return lines;
    }

private:
    static constexpr std::size_t kHello = 8;
    gfx::TextTable texts_{};
    char file_[32] = {};
    gfx::CGraphicsData graphics_;
    gfx::CGraphicsData* before_ = nullptr;
};

TEST_F(Tutorial, ATextIsCutAtSpaces) {
    // lines of at most 75 characters, the space stays at the line's end
    const std::u16string first = std::u16string(70, u'a') + u' ';
    const std::u16string second = std::u16string(74, u'b') + u' ';
    const std::u16string third = u"the end";
    const std::u16string text = first + second + third;
    thread.ShowTutorialText(&text, 253);
    EXPECT_EQ((std::vector<Line>{{first, 253}, {second, 255}, {third, 252}}), Lines());
    thread.ShowTutorialText(&text, 254);  // no mark at the last line
    EXPECT_EQ((std::vector<Line>{{first, 254}, {second, 255}, {third, 255}}), Lines());
}

TEST_F(Tutorial, OnlyFourLinesAreShown) {
    std::u16string text;
    for (int line = 0; line < 5; ++line) {
        text += std::u16string(74, static_cast<char16_t>(u'a' + line)) + u' ';
    }
    thread.ShowTutorialText(&text, 253);
    ASSERT_EQ(4u, Lines().size());
    EXPECT_EQ(u'd', Lines()[3].text[0]);
}

TEST_F(Tutorial, AStepsGoalBringsTheNext) {
    // step, the next one, the message's kind, the text
    SetTable(g_tutorialSteps, 0,
             {{0, 60, 254, 0}, {60, 110, 254, 0}, {110, 160, 254, 0}, {160, 570, 254, 0}, {570, 600, 254, 0}});
    thread.UpdateTutorial();  // step 0 is the start: always done
    EXPECT_EQ(60, world().tutorial_step);
    EXPECT_EQ((std::vector<Line>{{u"Hello", 254}}), Lines());

    thread.UpdateTutorial();
    EXPECT_EQ(60, world().tutorial_step);  // a woodcutter's hut, please
    Build(BuildingType::Woodcutter, 1);    // not somebody else's
    thread.UpdateTutorial();
    EXPECT_EQ(60, world().tutorial_step);
    Build(BuildingType::Woodcutter, 0).buildup = 3;  // (its site is enough)
    thread.UpdateTutorial();
    EXPECT_EQ(110, world().tutorial_step);

    for (int tower = 0; tower < 4; ++tower) {
        thread.UpdateTutorial();
        EXPECT_EQ(110, world().tutorial_step);
        Build(BuildingType::SmallTower, 0);
    }
    thread.UpdateTutorial();
    EXPECT_EQ(160, world().tutorial_step);

    world().settler_high_water = 3;
    for (std::uint32_t number = 1; number <= 3; ++number) {
        world().settlers[number].owner = 0;
        world().settlers[number].art = SettlerType::Geologist;
    }
    thread.UpdateTutorial();
    EXPECT_EQ(570, world().tutorial_step);
    world().players[0].soldier_strength = 169;
    thread.UpdateTutorial();
    EXPECT_EQ(570, world().tutorial_step);
    world().players[0].soldier_strength = 170;
    thread.UpdateTutorial();
    EXPECT_EQ(600, world().tutorial_step);
}

TEST_F(Tutorial, AWaitEndsByTimeOrByAClick) {
    // step, the next one, the message's kind, the text
    SetTable(g_tutorialSteps, 0, {{0, 10, 253, 0}, {10, 20, 253, 0}});
    thread.UpdateTutorial();
    EXPECT_EQ(100000, world().tutorial_wait);
    thread.UpdateTutorial();
    EXPECT_EQ(99999, world().tutorial_wait);
    EXPECT_EQ(10, world().tutorial_step);
    world().tutorial_wait = 1;  // what a click does
    thread.UpdateTutorial();
    EXPECT_EQ(10, world().tutorial_step);
    thread.UpdateTutorial();
    EXPECT_EQ(20, world().tutorial_step);
}

}  // namespace
}  // namespace s3re::game

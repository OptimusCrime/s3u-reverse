// What a click on the map means while the side panel waits for a place (logic/events/events_map.cpp, from 0x533008 on), what
// still works when the world stands still, the chat's line and scrolling at the screen's edges.

#include "game/enums/buildings.h"
#include "game/enums/commands.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/settlers/settler_groups.h"
#include "game/tables.h"
#include "tests/player_input.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <utility>

namespace s3re::game {
namespace {

constexpr std::int32_t kMenuBuilding = 4;
constexpr std::int32_t kMenuGroup = 5;
// The building menu's pages (re/process_events.md).
constexpr std::int32_t kWorkArea = 2;
constexpr std::int32_t kWorkAreaSet = 3;
constexpr std::int32_t kMarketplace = 4;
constexpr std::int32_t kHarbour = 5;
constexpr std::int32_t kSecondRoutePoint = 8;
constexpr std::int32_t kSlipway = 15;
constexpr std::int32_t kChooseSlipway = 16;
constexpr std::int32_t kChooseDock = 17;

constexpr std::uint8_t kNumber = 2;  // the building's

class MapClicks : public PlayerInput {
protected:
    MapClicks() {
        g_uiCellSize = 3;
        world->map_effects.SetMapSize(kSize, 200);
    }

    // The tile under the mouse at (kX, kY).
    void FindPlace() {
        world->TileAtScreenPoint(kX, kY);
        x_ = static_cast<std::uint8_t>(world->last_search_x);
        y_ = static_cast<std::uint8_t>(world->last_search_y);
    }
    // A building as far from that tile as `away` says, its menu open on a page that waits for a click.
    layout::Building& Select(BuildingType type, std::int32_t page, std::int32_t away = 3) {
        FindPlace();
        layout::Building& building = world->buildings[kNumber];
        building = {};
        building.owner = kPlayer;
        building.art = type;
        building.x = building.door_x = static_cast<std::uint16_t>(x_ - away);
        building.y = building.door_y = y_;
        world->building_high_water = kNumber;
        g_selectedBuilding = kNumber;
        world->ui_selection_mode = kMenuBuilding;
        world->ui_special_menu = page;
        return building;
    }
    Bytes Press() {
        Event(UiEventType::MouseMove, 0, kX, kY);
        Event(UiEventType::LeftDown, 0);
        return NextCommand();
    }
    Bytes Command(CommandId id, const Bytes& rest) const {
        Bytes command = {0x21, Value(id), 12, 0};
        command.insert(command.end(), rest.begin(), rest.end());
        return command;
    }

    std::uint8_t x_ = 0;
    std::uint8_t y_ = 0;
};

TEST_F(MapClicks, AWorkAreaInTheSameArea) {
    layout::Building& building = Select(BuildingType::Woodcutter, kWorkArea);
    Bytes command = Press();
    ASSERT_EQ(12u, command.size());
    command[11] = 0;  // (left over from the command before)
    command[3] = 0;
    EXPECT_EQ(Command(CommandId::SetWorkArea, {0, x_, 0, y_, 0, kNumber, kPlayer, 0}), command);
    EXPECT_EQ(kWorkAreaSet, world->ui_special_menu);

    Select(BuildingType::Woodcutter, kWorkArea);
    world->tiles[building.door_x][building.door_y].area = kArea + 1;
    EXPECT_TRUE(Press().empty());
    Select(BuildingType::Sawmill, kWorkArea);  // works at home
    world->tiles[building.door_x][building.door_y].area = kArea;
    EXPECT_TRUE(Press().empty());
    Select(BuildingType::Woodcutter, kWorkArea).owner = kEnemy;
    EXPECT_TRUE(Press().empty());
}

TEST_F(MapClicks, AWorkAreaOnAnObstacleMovesToTheNextTile) {
    Select(BuildingType::Forester, kWorkArea);
    world->tiles[x_][y_].area = 0;
    const Bytes command = Press();
    ASSERT_EQ(12u, command.size());
    EXPECT_NE((std::pair{x_, y_}), (std::pair{command[5], command[7]}));
    EXPECT_LE(TileDistance(command[5], command[7], x_, y_), 1);
}

TEST_F(MapClicks, ATradeRoutesPointsAreNumberedFromFour) {
    Select(BuildingType::Marketplace, kSecondRoutePoint);
    const Bytes command = Press();
    ASSERT_EQ(12u, command.size());
    EXPECT_EQ(Value(CommandId::SetTradeRoute), command[1]);
    EXPECT_EQ((Bytes{kPlayer, 5, 0, kNumber, 0, x_, 0, y_}), Bytes(command.begin() + 4, command.end()));
    EXPECT_EQ(kMarketplace, world->ui_special_menu);
}

TEST_F(MapClicks, ADockIsNearAndOfTheRightBuilding) {
    Select(BuildingType::Shipyard, kChooseSlipway, 24);
    EXPECT_EQ(Value(CommandId::SetShipyardDock), Press().at(1));
    EXPECT_EQ(kSlipway, world->ui_special_menu);
    Select(BuildingType::Shipyard, kChooseSlipway, 25);
    EXPECT_TRUE(Press().empty());
    Select(BuildingType::Shipyard, kChooseDock);
    EXPECT_TRUE(Press().empty());
    Select(BuildingType::Harbour, kChooseDock);
    EXPECT_EQ(Value(CommandId::SetHarbourDock), Press().at(1));
    EXPECT_EQ(kHarbour, world->ui_special_menu);
}

TEST_F(MapClicks, ASpellNeedsAMageItsManaAndToBeNear) {
    FindPlace();
    constexpr std::uint8_t kMage = 6;
    constexpr std::int32_t kChosen = 3;  // the spell's number and one
    constexpr std::uint32_t kSpell = 9;  // which one it is for the race
    SetTable(g_raceSpells, 2, {kSpell});
    SetTable(g_spellCastRange, kSpell, {10});
    layout::Settler& mage =
        PutSettler(kMage, SettlerType::Mage, kPlayer, static_cast<std::uint16_t>(x_ - 9), y_, SettlerJob::UnitIdle);
    layout::Player& player = world->players[kPlayer];
    player.race = Race::Roman;
    player.spell_mana[2] = 50;
    player.mana = 49;
    g_currentSettlerGroup = 0;
    GlobalSettlerGroups().counts[0] = 1;
    GlobalSettlerGroups().lists[0][0] = kMage;
    world->ui_selection_mode = kMenuGroup;
    world->ui_special_menu = 1;
    world->ui_2d29c = kChosen;
    EXPECT_TRUE(Press().empty());
    player.mana = 50;
    mage.x -= 1;  // at the distance of 10
    EXPECT_TRUE(Press().empty());
    mage.x += 1;
    const Bytes command = Press();
    ASSERT_EQ(12u, command.size());
    EXPECT_EQ(Value(CommandId::CastSpell), command[1]);
    EXPECT_EQ((Bytes{kPlayer, 2, 0, x_, 0, y_, 0, kMage}), Bytes(command.begin() + 4, command.end()));
    EXPECT_EQ(0, world->ui_2d29c);  // the next one has to be chosen again
}

// --- the world stands still: the game is over, or a message waits

TEST_F(MapClicks, NoCommandsWhileTheWorldStandsStill) {
    Select(BuildingType::Woodcutter, kWorkArea);
    g_worldUpdateDisabled = 1;
    EXPECT_TRUE(Press().empty());
    EXPECT_EQ(kX, thread.mouse_x);  // the mouse is followed
    g_worldUpdateDisabled = 0;
    EXPECT_FALSE(Press().empty());
}

// --- the chat

TEST_F(MapClicks, EnterOpensTheChatAndSendsTheLine) {
    constexpr std::uint8_t kEnter = 13;
    constexpr std::uint8_t kBackspace = 8;
    thread.message_count = 4;
    thread.message_index = 0;
    Key(kEnter);
    EXPECT_EQ(0, thread.chat_open);  // alone
    g_gameSettings->multiplayer = 1;
    DirkPlayer setup;
    setup.player_id = 3;
    setup.name = "Anna";
    g_gameSettings->player_setups.Append(setup);
    thread.setup_3b8 = 3;
    world->players[2].chat_recipient = 1;
    world->players[2].net_slot = 1;
    world->players[4].chat_recipient = 1;
    world->players[4].net_slot = 5;

    Key(kEnter);
    EXPECT_NE(0, thread.chat_open);
    const std::size_t prompt = thread.chat_text.size();
    EXPECT_EQ(u"Anna", thread.chat_text.substr(0, 4));
    Key(kEnter);  // nothing written: nothing sent
    EXPECT_EQ(0, thread.chat_open);
    EXPECT_TRUE(NextCommand().empty());

    Key(kEnter);
    const auto type = [this](char16_t character) {
        UiEvent event{};
        event.type = UiEventType::Char;
        event.character = character;
        thread.ui_events->Push(event.dwords, 5, false);
        thread.ProcessEvents();
    };
    type(u'x');
    Key(kBackspace);
    Key(kBackspace);  // the name stays
    type(u'H');
    type(u'i');
    Key(kEnter);
    EXPECT_EQ(u"Hi", thread.messages[0].text.substr(prompt));  // shown here too
    const Bytes line = NextCommand();
    ASSERT_GE(line.size(), 12 + 2 * (prompt + 2));
    EXPECT_EQ(6, line[0]);
    EXPECT_EQ(3, line[4]);
    EXPECT_EQ(prompt + 2, line[5]);
    EXPECT_EQ(1 << 1 | 1 << 5, line[8]);  // who reads it
    EXPECT_EQ('H', line[12 + 2 * prompt]);
    EXPECT_EQ('i', line[14 + 2 * prompt]);
    EXPECT_EQ(u"", thread.chat_text);
}

// --- the screen's edges

TEST_F(MapClicks, TheEdgesScrollWithTheTime) {
    g_scrollSpeed = 10;
    thread.previous_step_time = 1000;
    thread.step_time = 1040;
    const std::int32_t x = world->camera_x;
    const std::int32_t y = world->camera_y;
    g_scrollMode = 0;
    Event(UiEventType::MouseMove, 0, 639, 479);
    EXPECT_EQ(x, world->camera_x);
    g_scrollMode = 1;
    thread.ProcessEvents();
    EXPECT_EQ(x + 20, world->camera_x);  // 40 ms * 10 / 20
    EXPECT_EQ(y + 20, world->camera_y);
    Event(UiEventType::MouseMove, 0, 0, 200);
    EXPECT_EQ(x, world->camera_x);
    Event(UiEventType::MouseMove, 0, 300, 0);
    EXPECT_EQ(y, world->camera_y);
    Event(UiEventType::MouseMove, 0, 638, 478);
    EXPECT_EQ(x, world->camera_x);
    g_scrollMode = 0;
}

}  // namespace
}  // namespace s3re::game

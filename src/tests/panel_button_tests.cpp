// The buttons of the side panel (logic/events/, CLogicThread::ProcessEvents 0x524fa0): which command a click sends, which
// menu it opens, which text the mouse resting on it shows. The panel is a grid of 40 x 106 cells; where the buttons are,
// and the commands' bytes, is in re/process_events.md and re/execute_commands.md.

#include "game/enums/buildings.h"
#include "game/enums/commands.h"
#include "game/enums/goods.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/settlers/settler_groups.h"
#include "game/tables.h"
#include "tests/player_input.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace s3re::game {
namespace {

constexpr std::int32_t kMenuBuild = 1;
constexpr std::int32_t kMenuStatistics = 2;
constexpr std::int32_t kMenuSettlers = 3;
constexpr std::int32_t kMenuBuilding = 4;
constexpr std::int32_t kMenuGroup = 5;
constexpr std::int32_t kMenuPlayers = 6;
constexpr std::int32_t kMenuSaveLoad = 7;
constexpr std::int32_t kMenuMessages = 8;

constexpr std::uint8_t Byte(CommandId id) { return static_cast<std::uint8_t>(id); }

class PanelButtons : public PlayerInput {
protected:
    static constexpr std::int32_t kNumber = 0x0102;  // a building with two different bytes

    PanelButtons() {
        g_uiCellSize = 3;
        g_drawOriginX = 10;
        g_drawOriginY = 150;
        g_campaignMission = 0;
        world->map_effects.SetMapSize(kSize, 200);
        layout::Player& player = world->players[kPlayer];
        player.active = 1;
        player.race = Race::Egyptian;
        thread.area_in_view = 1;
        thread.area_high = 0;
        thread.area_low = kArea;
    }

    void PointAt(std::int32_t column, std::int32_t row) {
        Event(UiEventType::MouseMove, 0, static_cast<std::uint16_t>(10 + 3 * column + 1),
              static_cast<std::uint16_t>(150 + 3 * row + 1));
    }
    void Press(std::int32_t column, std::int32_t row) {
        PointAt(column, row);
        Event(UiEventType::LeftDown, 0);
    }
    // The text that is shown when the mouse has rested for ten steps (of group 8; 0xffff: none).
    std::uint32_t TextAt(std::int32_t column, std::int32_t row) {
        PointAt(column, row);
        thread.tooltip = 0xffffffff;
        for (int step = 0; step < 12; ++step) {
            thread.ProcessEvents();
        }
        return thread.tooltip & 0xffff;
    }

    void Open(std::int32_t menu, std::int32_t page = 0) {
        world->ui_selection_mode = menu;
        world->ui_special_menu = page;
    }
    layout::Building& Select(BuildingType type, std::int32_t page = 0) {
        layout::Building& building = world->buildings[kNumber];
        building = {};
        building.owner = kPlayer;
        building.art = type;
        building.x = building.y = 30;
        world->building_high_water = kNumber;
        g_selectedBuilding = kNumber;
        Open(kMenuBuilding, page);
        return building;
    }
    Bytes Sent(std::int32_t column, std::int32_t row) {
        Press(column, row);
        return NextCommand();
    }
};

// --- the tabs

TEST_F(PanelButtons, TheTabsOpenTheMenus) {
    Press(2, 1);
    EXPECT_EQ(kMenuBuild, world->ui_selection_mode);
    Press(26, 8);
    EXPECT_EQ(kMenuStatistics, world->ui_selection_mode);
    Press(39, 4);
    EXPECT_EQ(kMenuSettlers, world->ui_selection_mode);
    Press(14, 4);  // between two tabs
    EXPECT_EQ(kMenuSettlers, world->ui_selection_mode);
    Press(7, 103);
    EXPECT_EQ(kMenuSaveLoad, world->ui_selection_mode);
    EXPECT_EQ(Bytes{}, NextCommand());
}

TEST_F(PanelButtons, RestingOnATabShowsItsTextAndOpensNothing) {
    EXPECT_EQ(0x4au, TextAt(2, 1));
    EXPECT_EQ(0x8fu, TextAt(0, 97));
    EXPECT_EQ(0, world->ui_selection_mode);
    EXPECT_EQ(1u, thread.pending_ui_refresh);
}

TEST_F(PanelButtons, AMessageButtonGoesToItsPlaceAndBack) {
    world->notifications[1][0] = {1, 40, 41};
    world->notifications[1][1] = {1, 20, 21};
    const std::int32_t cameraX = world->camera_x;
    const std::int32_t cameraY = world->camera_y;

    Press(8, 100);  // the first list is empty
    EXPECT_EQ(0, world->ui_selection_mode);
    Press(16, 100);
    EXPECT_EQ(kMenuMessages, world->ui_selection_mode);
    EXPECT_NE(cameraX, world->camera_x);
    EXPECT_EQ(20, world->notifications[1][0].x);  // the next one moved up
    EXPECT_EQ(0, world->notifications[1][1].type);

    // Back to the tile that was called the middle of the screen. Quirk of the original: ScreenCenterTileY 0x515980 counts
    // the rows drawn below the screen too, so the view comes back 18 rows (of 9 pixels) further down and 4 tiles to the
    // right.
    Press(17, 84);
    EXPECT_EQ(0, world->ui_selection_mode);
    EXPECT_EQ(cameraX + 4 * 16, world->camera_x);
    EXPECT_EQ(cameraY + 18 * 9, world->camera_y);
}

// --- building

TEST_F(PanelButtons, TheBuildMenuChoosesABuilding) {
    Open(kMenuBuild);
    Press(0, 11);
    EXPECT_EQ(1, world->ui_selection_param1);
    Press(1, 22);
    EXPECT_EQ(Value(BuildingType::Woodcutter), static_cast<std::uint32_t>(world->ui_cursor_mode));
    Press(20, 22);  // the gap between the columns
    EXPECT_EQ(1, world->ui_selection_param2);
    Press(1, 82);  // the sixth row: each race its own
    EXPECT_EQ(Value(BuildingType::GemMine), static_cast<std::uint32_t>(world->ui_cursor_mode));
    world->players[kPlayer].race = Race::Roman;
    Press(1, 82);
    EXPECT_EQ(Value(BuildingType::CharcoalBurner), static_cast<std::uint32_t>(world->ui_cursor_mode));
    EXPECT_EQ(5u, TextAt(21, 34));  // the forester's

    Press(30, 18);
    EXPECT_EQ(4, world->ui_selection_param1);
    EXPECT_EQ(0, world->ui_selection_param2);  // nothing chosen on the new page
}

TEST_F(PanelButtons, MissionFiftyFiveHasNoForester) {
    Open(kMenuBuild);
    world->ui_selection_param1 = 1;
    g_campaignMission = 55;
    Press(21, 34);
    EXPECT_EQ(0, world->ui_cursor_mode);
    g_campaignMission = 54;
    Press(21, 34);
    EXPECT_EQ(Value(BuildingType::Forester), static_cast<std::uint32_t>(world->ui_cursor_mode));
}

// --- a building

TEST_F(PanelButtons, AWorkshopIsStoppedAndStarted) {
    layout::Building& building = Select(BuildingType::Sawmill);
    building.request_flags = 1;  // it works
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetBuildingWorking), 8, 0, 1, 2, 0, kPlayer}), Sent(1, 23));
    building.request_flags = 0;
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetBuildingWorking), 8, 0, 1, 2, 1, kPlayer}), Sent(6, 28));
    building.owner = kEnemy;
    EXPECT_EQ(Bytes{}, Sent(1, 23));
    building.owner = kPlayer;
    building.art = BuildingType::SmallResidence;  // nothing to stop
    EXPECT_EQ(Bytes{}, Sent(1, 23));
}

TEST_F(PanelButtons, ASiteGetsPriorityWhileThereIsRoom) {
    layout::Building& site = Select(BuildingType::Sawmill);
    site.buildup = 1;
    site.request_flags = 1;
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::PrioritizeSite), 8, 0, 1, 2, kPlayer, 0}), Sent(8, 23));
    world->players[kPlayer].settler_lists[2] = 10;  // ten wishes are open already
    EXPECT_EQ(Bytes{}, Sent(8, 23));
    site.request_flags = 0x1f;
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::UnprioritizeSite), 8, 0, 1, 2, kPlayer, 0}), Sent(8, 23));
}

TEST_F(PanelButtons, DestroyingAsksFirst) {
    Select(BuildingType::Sawmill);
    EXPECT_EQ(Bytes{}, Sent(34, 23));
    EXPECT_EQ(1, world->ui_special_menu);
    EXPECT_EQ(Bytes{}, Sent(23, 87));  // no
    EXPECT_EQ(0, world->ui_special_menu);
    Press(34, 23);
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::DestroyBuilding), 8, 0, 1, 2, kPlayer, 0}), Sent(3, 87));
    EXPECT_EQ(0, world->ui_special_menu);
    Select(BuildingType::Storehouse, 1);
    Press(23, 87);
    EXPECT_EQ(18, world->ui_special_menu);  // back to its goods
}

TEST_F(PanelButtons, TheGarrisonButtonsAreNumberedOneToEight) {
    Select(BuildingType::LargeTower);
    std::uint8_t op = 1;
    for (const std::int32_t row : {74, 86}) {
        for (const std::int32_t column : {2, 12, 22, 32}) {
            EXPECT_EQ((Bytes{0x21, Byte(CommandId::ChangeGarrison), 8, 0, 1, 2, kPlayer, op}), Sent(column, row));
            ++op;
        }
    }
    EXPECT_EQ(Bytes{}, Sent(8, 74));
    g_gameOutcome = 0;  // not while there is no game
    EXPECT_EQ(Bytes{}, Sent(2, 74));
}

TEST_F(PanelButtons, AWarMachineWorkshopBuildsByRace) {
    Select(BuildingType::BallistaWorkshop, 14);
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetWorkshopProduction), 8, 0, kPlayer, 0x11, 1, 2}), Sent(1, 42));
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetWorkshopProduction), 8, 0, kPlayer, 0x21, 1, 2}), Sent(12, 67));
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetWorkshopProduction), 8, 0, kPlayer, 0, 1, 2}), Sent(1, 23));
    world->players[kPlayer].race = Race::Amazon;  // a gong has one only
    EXPECT_EQ(Bytes{}, Sent(12, 67));
}

TEST_F(PanelButtons, AShipNeedsASlipway) {
    layout::Building& yard = Select(BuildingType::Shipyard, 15);
    yard.dock_direction = 0xffff;
    EXPECT_EQ(Bytes{}, Sent(1, 35));
    yard.dock_direction = 2;
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetWorkshopProduction), 8, 0, kPlayer, 0x31, 1, 2}), Sent(1, 35));
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetWorkshopProduction), 8, 0, kPlayer, 0x41, 1, 2}), Sent(1, 45));
    yard.workshop.state = 0x31;  // the slipway stays where it is while a ship is on it
    Press(33, 35);
    EXPECT_EQ(15, world->ui_special_menu);
    yard.workshop.state = 0;
    Press(33, 35);
    EXPECT_EQ(16, world->ui_special_menu);
}

TEST_F(PanelButtons, AMarketplacesOrders) {
    layout::Building& market = Select(BuildingType::Marketplace, 4);
    market.trade = 3;
    world->trades[3].mode = 2;  // the last of three
    for (std::size_t line = 0; line < 36; ++line) {
        SetTable(g_tradeMenuGoods, line, {line == 8 ? 5 : -1});
    }
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetTradeRoute), 12, 0, kPlayer, 2, 1, 2, 0, 0, 0, 0}), Sent(0, 22));

    Press(8, 34);  // the second line has no good
    EXPECT_EQ(0, world->ui_2d2a4[1]);
    Press(14, 43);  // line 1, column 2
    EXPECT_EQ(8, world->ui_2d2a4[1]);
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetTradeRoute), 12, 0, kPlayer, 8, 1, 2, 8, 0, 0, 0}), Sent(1, 88));
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetTradeRoute), 12, 0, kPlayer, 9, 1, 2, 8, 0, 0, 0}), Sent(7, 88));
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetTradeRoute), 12, 0, kPlayer, 10, 1, 2, 8, 8, 0, 0}), Sent(15, 88));
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetTradeRoute), 12, 0, kPlayer, 11, 1, 2, 8, 1, 0, 0}), Sent(27, 88));

    Press(12, 29);
    EXPECT_EQ(8, world->ui_special_menu);  // the second route
}

TEST_F(PanelButtons, AStorehouseTakesAGoodTheRaceHas) {
    Select(BuildingType::Storehouse, 18);
    SetTable(g_goodsChoiceGrid, 0,
             {static_cast<std::int8_t>(Good::Wine), static_cast<std::int8_t>(Good::Coal), std::int8_t{0}});
    EXPECT_EQ(Bytes{}, Sent(2, 58));   // wine is the Romans'
    EXPECT_EQ(Bytes{}, Sent(14, 58));  // nothing there
    Press(8, 58);
    const auto coal = static_cast<std::uint8_t>(Good::Coal);
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetStorehouseGoods), 8, 0, 1, 2, kPlayer, coal}), NextCommand());
    // and the good goes up in the order of the area around it
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::ChangeTransportOrder), 12, 0, coal, 1, kPlayer, 0, kArea, 0, 0, 0}),
              NextCommand());
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetStorehouseGoods), 8, 0, 1, 2, kPlayer, 0xff}), Sent(1, 23));
}

TEST_F(PanelButtons, ButtonsThatLeadToOtherMenus) {
    Select(BuildingType::Barracks);
    Press(17, 23);
    EXPECT_EQ(kMenuSettlers, world->ui_selection_mode);
    EXPECT_EQ(3, world->ui_2d2a0);
    Select(BuildingType::Toolsmith);
    Press(17, 23);
    EXPECT_EQ(kMenuStatistics, world->ui_selection_mode);
    EXPECT_EQ(2, world->ui_2d290[0]);

    // an input good: who gets it
    Select(BuildingType::IronSmelter);
    g_panelInputGoods[1] = static_cast<std::int32_t>(Good::Coal);
    g_panelInputColumns[1] = 20;
    Press(16, 85);
    EXPECT_EQ(kMenuBuilding, world->ui_selection_mode);
    Press(17, 85);
    EXPECT_EQ(kMenuStatistics, world->ui_selection_mode);
    EXPECT_EQ(3, world->ui_2d290[0]);
    EXPECT_EQ(1, world->ui_2d2a4[2]);
    EXPECT_EQ(0, g_selectedBuilding);
    g_panelInputGoods[1] = 0;
}

// --- the goods

class GoodsButtons : public PanelButtons {
protected:
    void OpenPage(std::int32_t page) {
        Open(kMenuStatistics);
        world->ui_2d290[0] = page;
    }
    std::vector<std::int32_t> Shares() const { return {world->ui_2d2a4 + 2, world->ui_2d2a4 + 9}; }
};

TEST_F(GoodsButtons, ToolsAreOrderedAndShared) {
    OpenPage(2);
    // rows of six from 28, the weapons after a gap from 76; a slider of 17 steps
    EXPECT_EQ(
        (Bytes{0x21, Byte(CommandId::ChangeGoodsPriority), 12, 0, Value(Good::Shovel), 1, kPlayer, 0, kArea, 0, 0, 0}),
        Sent(14, 34));
    EXPECT_EQ(
        (Bytes{0x21, Byte(CommandId::ChangeGoodsPriority), 12, 0, Value(Good::Shovel), 0, kPlayer, 0, kArea, 0, 0, 0}),
        Sent(17, 39));
    EXPECT_EQ(
        (Bytes{0x21, Byte(CommandId::SetGoodsSetting), 12, 0, Value(Good::Spear), 16, kPlayer, 0, kArea, 0, 0, 0}),
        Sent(36, 89));
    EXPECT_EQ(Bytes{}, Sent(36, 88));
    thread.area_in_view = 0;
    EXPECT_EQ(Bytes{}, Sent(14, 34));
}

TEST_F(GoodsButtons, WhoGetsAGoodDependsOnTheRace) {
    OpenPage(3);
    Press(2, 37);  // iron: after the two smiths and the barracks each race's own workshop
    EXPECT_EQ((std::vector<std::int32_t>{2, 7, 8, 9, 11, 0, 0}), Shares());
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetAreaCondition), 12, 0, 11, 3, kPlayer, 0, kArea, 0, 0, 0}),
              Sent(23, 35 + 3 * 11));
    EXPECT_EQ(Bytes{}, Sent(23, 35 + 4 * 11));  // an empty line
}

TEST_F(GoodsButtons, HoneyHasTwoOrders) {
    // Quirk of the original: here (0x52a3c7) the Amazons' fourth good has its two users the other way round than when it
    // is clicked in a building (0x532940).
    world->players[kPlayer].race = Race::Amazon;
    OpenPage(3);
    Press(2, 51);
    EXPECT_EQ((std::vector<std::int32_t>{4, 49, 48, 0, 0, 0, 0}), Shares());
    Select(BuildingType::Meadery);
    g_panelInputGoods[0] = static_cast<std::int32_t>(Good::Honey);
    g_panelInputColumns[0] = 10;
    Press(10, 85);
    EXPECT_EQ((std::vector<std::int32_t>{4, 48, 49, 0, 0, 0, 0}), Shares());
    g_panelInputGoods[0] = 0;
}

TEST_F(GoodsButtons, TheOrderOfTheCarriers) {
    OpenPage(4);
    EXPECT_EQ(Bytes{}, Sent(1, 86));  // no good chosen
    world->ui_2d2a4[0] = 5;
    std::uint8_t operation = 1;  // on, off, to the top, up, down, to the end
    for (const std::int32_t column : {1, 7, 15, 21, 27, 33}) {
        EXPECT_EQ((Bytes{0x21, Byte(CommandId::ChangeTransportOrder), 12, 0, 5, operation, kPlayer, 0, kArea, 0, 0, 0}),
                  Sent(column, 86));
        ++operation;
    }
}

// --- the settlers

TEST_F(PanelButtons, CarriersBecomeSpecialistsInTheMiddleOfTheScreen) {
    Open(kMenuSettlers);
    world->ui_2d2a0 = 2;
    const auto x = static_cast<std::uint8_t>(world->ScreenCenterTileX());
    const auto y = static_cast<std::uint8_t>(world->ScreenCenterTileY());
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::ConvertCarriers), 12, 0, 1, kPlayer, 0, x, 0, y, 5, 0}), Sent(13, 62));
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::ConvertCarriers), 12, 0, 4, kPlayer, 0, x, 0, y, 1, 0}), Sent(37, 87));
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::ChangeToolSettings), 12, 0, 2, 0, kPlayer, 0, kArea, 0, 0, 0}), Sent(2, 43));
    thread.area_in_view = 0;
    EXPECT_EQ(Bytes{}, Sent(13, 62));
}

TEST_F(PanelButtons, APromotionNeedsTheMana) {
    Open(kMenuSettlers);
    world->ui_2d2a0 = 3;
    layout::Player& player = world->players[kPlayer];
    player.mana_total = 99;
    player.promotion_cost = 100;
    EXPECT_EQ(Bytes{}, Sent(14, 43));
    player.mana_total = 100;
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::PromoteSoldiers), 8, 0, kPlayer, 2, 0, 0}), Sent(14, 43));
    player.soldier_levels[1] = 2;  // the highest
    EXPECT_EQ(Bytes{}, Sent(14, 43));
}

TEST_F(PanelButtons, TheAreasSwitchIsTurned) {
    Open(kMenuSettlers);
    world->ui_2d2a0 = 3;
    world->areas[kArea].setting_241 = 1;
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::ChangeToolSettings), 12, 0, 10, 0, kPlayer, 0, kArea, 0, 0, 0}),
              Sent(16, 86));
    world->areas[kArea].setting_241 = 0;
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::ChangeToolSettings), 12, 0, 10, 1, kPlayer, 0, kArea, 0, 0, 0}),
              Sent(16, 86));
}

// --- a group

class GroupButtons : public PanelButtons {
protected:
    void Choose(std::initializer_list<std::uint16_t> settlers) {
        SettlerGroups& groups = GlobalSettlerGroups();
        groups.counts[0] = 0;
        for (const std::uint16_t settler : settlers) {
            groups.lists[0][groups.counts[0]++] = settler;
        }
        g_currentSettlerGroup = 0;
        g_settlerGroupChanged[0] = 0;
    }
};

TEST_F(GroupButtons, HoldPositionSendsAChangedGroupFirst) {
    Choose({1, 2, 0x0103});
    Open(kMenuGroup);
    g_settlerGroupChanged[0] = 1;
    Press(4, 82);
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::SetSettlerGroup), 16, 0, kPlayer, 0, 0, 3, 0, 1, 0, 2, 1, 3, 0, 0}),
              NextCommand());
    // (the last byte isn't set: the count of the command before)
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::HoldPosition), 8, 0, kPlayer, 0, 0, 3}), NextCommand());
    Press(4, 82);
    EXPECT_EQ((std::vector{CommandId::HoldPosition}), Commands());
}

TEST_F(GroupButtons, PioneersWorkWhereTheyAreOnAverage) {
    Choose({1, 2, 4});  // at x = 20, 22 and 26
    Open(kMenuGroup, 5);
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::MoveUnitsMode2), 12, 0, kPlayer, 0, 0, 22, 0, 20, 0, 0}), Sent(36, 91));
}

TEST_F(GroupButtons, OnlyShipsOnTheWaterUnload) {
    world->settlers[1].art = SettlerType::Ferry;
    world->settlers[2].art = SettlerType::Ferry;
    world->tiles[world->settlers[2].x][world->settlers[2].y].terrain = 5;
    Choose({1, 2, 3});
    Open(kMenuGroup, 2);
    EXPECT_EQ((Bytes{0x21, Byte(CommandId::UnloadShip), 8, 0, kPlayer, 0, 2, 0}), Sent(4, 82));
    EXPECT_EQ(Bytes{}, NextCommand());
}

TEST_F(GroupButtons, ASpellIsChosenForItsMana) {
    world->settlers[1].art = SettlerType::Mage;
    Choose({1});
    Open(kMenuGroup, 1);
    layout::Player& player = world->players[kPlayer];
    player.mana = 50;
    player.spell_mana[7] = 51;
    player.spell_mana[6] = 50;
    EXPECT_EQ(0x40u, TextAt(4, 37));
    Press(4, 30);  // the topmost is the last
    EXPECT_EQ(0, world->ui_2d29c);
    Press(4, 37);
    EXPECT_EQ(7, world->ui_2d29c);
    Press(4, 82);  // and not after all
    EXPECT_EQ(0, world->ui_2d29c);
}

TEST_F(GroupButtons, WithoutTheMageItsMenuCloses) {
    Choose({1});  // a swordsman
    Open(kMenuGroup, 1);
    Press(20, 50);
    EXPECT_EQ(0, world->ui_selection_mode);
}

// --- who reads the chat

TEST_F(PanelButtons, TheChatsReadersByPlayerAndTeam) {
    Open(kMenuPlayers);
    g_activePlayerCount = 3;
    for (const int k : {2, 3, 5}) {
        world->players[k].active = 1;
        world->players[k].team = static_cast<std::uint8_t>(k);
    }
    world->players[3].team = world->players[kPlayer].team;
    const auto readers = [&] {
        Bytes who;
        for (const int k : {1, 2, 3, 5}) {
            who.push_back(world->players[k].chat_recipient);
        }
        return who;
    };
    Press(5, 29);
    EXPECT_EQ((Bytes{1, 0, 1, 0}), readers());  // the team
    Press(5, 29);
    EXPECT_EQ((Bytes{1, 1, 1, 1}), readers());  // it was: everybody
    Press(5, 29);
    EXPECT_EQ((Bytes{1, 0, 1, 0}), readers());
}

// --- the keyboard

using Keyboard = GroupButtons;

TEST_F(Keyboard, PStopsTheGameAndGoesOn) {
    Key('P');
    EXPECT_EQ(1, thread.pause_state);
    EXPECT_EQ(9, world->ui_selection_mode);
    Press(2, 1);  // no buttons meanwhile
    EXPECT_EQ(9, world->ui_selection_mode);
    Key('P');
    EXPECT_EQ(0, thread.pause_state);
    EXPECT_EQ(0, world->ui_selection_mode);
}

TEST_F(Keyboard, AGroupIsStoredUnderANumber) {
    Choose({1, 2});
    Key('4', kAlt);
    EXPECT_EQ(4, g_currentSettlerGroup);
    EXPECT_EQ((Group{1, 2}), Selected());
    EXPECT_EQ(0, GlobalSettlerGroups().counts[0]);  // in one group at a time
    Choose({3});
    Key('4');
    EXPECT_EQ((Group{1, 2}), Selected());
}

TEST_F(Keyboard, TabKeepsTheWounded) {
    SetTable(g_settlerTypeStartHealth, static_cast<std::size_t>(Value(SettlerType::Swordsman1)), {100});
    SetTable(g_settlerTypeStartHealth, static_cast<std::size_t>(Value(SettlerType::Bowman1)), {80});
    world->settlers[1].health = 100;
    world->settlers[2].health = 79;
    world->settlers[3].health = 100;
    Choose({1, 2, 3});
    Key(9);
    EXPECT_EQ((Group{2}), Selected());
}

TEST_F(Keyboard, LettersOpenThePages) {
    Key('E');
    EXPECT_EQ(kMenuBuild, world->ui_selection_mode);
    EXPECT_EQ(3, world->ui_selection_param1);
    Key('S');
    EXPECT_EQ(kMenuStatistics, world->ui_selection_mode);
    EXPECT_EQ(2, world->ui_2d290[0]);
    Key('Y');  // where a German keyboard has its Z, and the other way round
    EXPECT_EQ(1, world->ui_2d2a0);
    Key('V');
    EXPECT_EQ(4, world->ui_2d2a0);
    Key('Z');
    EXPECT_EQ(1, world->ui_2d2a0);
    Key('G');  // no objectives in this game
    EXPECT_EQ(kMenuSettlers, world->ui_selection_mode);
}

TEST_F(Keyboard, TheVolumeHasItsEnds) {
    thread.volume = -10;
    Key(0x6b);
    EXPECT_EQ(0, thread.volume);
    Key(0x6d);
    EXPECT_EQ(-20, thread.volume);
    thread.volume = -9990;
    Key(0x6d);
    EXPECT_EQ(-10000, thread.volume);
}

TEST_F(Keyboard, TheArrowsScrollByTwiceTheSpeed) {
    g_scrollSpeed = 8;
    const std::int32_t x = world->camera_x;
    const std::int32_t y = world->camera_y;
    Key(0x27);
    Key(0x28);
    EXPECT_EQ(x + 16, world->camera_x);
    EXPECT_EQ(y + 16, world->camera_y);
}

}  // namespace
}  // namespace s3re::game

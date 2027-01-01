// The player's mouse on the map (logic/events/, CLogicThread::ProcessEvents 0x524fa0): what a click or a dragged box
// selects, and the commands a right click sends for the selection. The events come through the thread's queue, as the
// draw thread puts them there; the commands are read from its queue to the network.

#include "game/enums/buildings.h"
#include "game/enums/commands.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/logic/events/process_events.h"
#include "game/logic/logic_thread_layout.h"
#include "game/settlers/settler_groups.h"
#include "tests/job_world.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
namespace {

using events::UiEvent;
using events::UiEventType;
using Bytes = std::vector<std::uint8_t>;
using Group = std::vector<std::uint16_t>;

constexpr std::uint8_t kShift = events::kModShift;
constexpr std::uint8_t kAlt = events::kModAlt;
constexpr std::uint8_t kCtrl = events::kModCtrl;

// What was drawn at a place: the settler's class (g_settlerTypeClass), or 100 for a building.
constexpr std::uint16_t kSoldier = 1;
constexpr std::uint16_t kCarrier = 11;
constexpr std::uint16_t kBuilding = 100;

constexpr std::int32_t kMenuBuildingInfo = 4;
constexpr std::int32_t kMenuGroups = 5;

class Mouse : public JobWorld {
protected:
    static constexpr std::uint16_t kX = 400;  // somewhere on the map
    static constexpr std::uint16_t kY = 300;

    Mouse() {
        thread.world.reset(world.get());
        thread.ui_events = &input_;
        thread.toNet = &toNet_;
        world->local_player = kPlayer;
        g_gameOutcome = -1;
        // 640 x 480
        g_displayMode = 1;
        g_displayWidth = 640;
        g_displayHeight = 480;
        g_screenWidth = 504;
        g_screenHeight = 480;
        g_sidebarWidth = 136;
        g_minimapBottom = 142;
        world->CenterCameraOnTile(30, 30);
        world->camera_drawn_x = world->camera_x;
        world->camera_drawn_y = world->camera_y;
        g_currentSettlerGroup = -1;
        GlobalSettlerGroups() = {};
        ForgetDrawn();
        PutSettler(1, SettlerType::Swordsman1, kPlayer, 20, 20, SettlerJob::UnitIdle);
        PutSettler(2, SettlerType::Bowman1, kPlayer, 22, 20, SettlerJob::UnitIdle);
        PutSettler(3, SettlerType::Swordsman1, kPlayer, 24, 20, SettlerJob::UnitIdle);
        PutSettler(4, SettlerType::Carrier, kPlayer, 26, 20, SettlerJob::UnitIdle);
        PutSettler(5, SettlerType::Swordsman1, kEnemy, 28, 20, SettlerJob::UnitIdle);
    }
    ~Mouse() override {
        static_cast<void>(thread.world.release());
        thread.ui_events = nullptr;
        thread.toNet = nullptr;
        ForgetDrawn();
        g_gameOutcome = 0;
        g_selectedBuilding = 0;
        g_currentSettlerGroup = -1;
    }

    // --- what the draw thread left on the screen

    static void ForgetDrawn() {
        g_hitAreaReadCount = 0;
        g_hitAreaReadHalf = 0;
    }
    static void Drawn(std::uint16_t kind, std::int16_t x, std::int16_t y, std::uint16_t number) {
        const std::int32_t entry = g_hitAreaReadCount;
        g_hitAreas.get()[2 * entry] = {kind, x, y, number, 0};  // (every second entry: two halves in turn)
        g_hitAreaReadCount = entry + 1;
    }

    // --- the player

    void Event(UiEventType type, std::uint8_t modifiers, std::uint16_t x = 0, std::uint16_t y = 0) {
        UiEvent event;
        std::memset(&event, 0, sizeof(event));
        event.type = type;
        event.modifiers = modifiers;
        event.x = x;
        event.y = y;
        input_.Push(event.dwords, 5, false);
        thread.ProcessEvents();
    }
    void Drag(std::uint16_t fromX, std::uint16_t fromY, std::uint16_t toX, std::uint16_t toY,
              std::uint8_t modifiers = 0) {
        Event(UiEventType::MouseMove, 0, fromX, fromY);
        Event(UiEventType::LeftDown, modifiers);
        Event(UiEventType::MouseMove, 0, toX, toY);
        Event(UiEventType::LeftUp, modifiers);
    }
    void Click(std::uint8_t modifiers = 0) { Drag(kX, kY, kX, kY, modifiers); }
    void RightClick(std::uint8_t modifiers = 0, std::int32_t steps = 0) {
        Event(UiEventType::RightDown, modifiers);
        world->command_attempts += steps;
        Event(UiEventType::RightUp, modifiers, kX, kY);
    }

    static Group Selected() {
        Group group;
        for (std::uint32_t i = 0; i < SettlersInGroup(g_currentSettlerGroup); ++i) {
            group.push_back(GlobalSettlerGroups().lists[g_currentSettlerGroup][i]);
        }
        return group;
    }

    // --- the commands

    Bytes NextCommand() {
        if (toNet_.count == 0) {
            return {};
        }
        Bytes bytes(4);
        std::memcpy(bytes.data(), toNet_.Pop(), 4);
        const std::uint32_t size = bytes[2];
        while (bytes.size() < size) {
            bytes.resize(bytes.size() + 4);
            std::memcpy(bytes.data() + bytes.size() - 4, toNet_.Pop(), 4);
        }
        return bytes;
    }
    std::vector<CommandId> Commands() {
        std::vector<CommandId> ids;
        for (Bytes command = NextCommand(); !command.empty(); command = NextCommand()) {
            ids.push_back(static_cast<CommandId>(command[1]));
        }
        return ids;
    }

    CLogicThread thread;

private:
    MessageQueue input_{256};
    MessageQueue toNet_{256};
};

using Ids = std::vector<CommandId>;

// --- selecting

TEST_F(Mouse, AClickSelectsTheSettlerUnderIt) {
    Drawn(kCarrier, kX + 40, kY, 4);  // too far to the right
    Drawn(kSoldier, kX + 2, kY + 20, 1);
    Drawn(kSoldier, kX + 4, kY + 22, 3);
    Click();
    EXPECT_EQ((Group{1}), Selected());  // one only
    EXPECT_EQ(kMenuGroups, world->ui_selection_mode);
}

TEST_F(Mouse, AClickReachesLowerThanHigher) {
    // from 5 pixels above to 32 below: a settler's place is at its feet
    Drawn(kSoldier, kX, kY - 6, 1);
    Drawn(kSoldier, kX, kY + 33, 2);
    Click();
    EXPECT_EQ((Group{}), Selected());
    Drawn(kSoldier, kX, kY + 32, 3);
    Click();
    EXPECT_EQ((Group{3}), Selected());
}

TEST_F(Mouse, ShiftAddsToTheSelection) {
    Drawn(kSoldier, kX, kY, 1);
    Click();
    ForgetDrawn();
    Drawn(kSoldier, kX, kY, 2);
    Click(kShift);
    EXPECT_EQ((Group{1, 2}), Selected());
    Click(kShift);  // (who is in it already isn't added again)
    EXPECT_EQ((Group{1, 2}), Selected());
    Click();
    EXPECT_EQ((Group{2}), Selected());
}

TEST_F(Mouse, ABoxTakesTheSoldiersAndLeavesTheCarriers) {
    Drawn(kCarrier, 310, 210, 4);
    Drawn(kSoldier, 320, 220, 1);
    Drawn(kSoldier + 1, 330, 230, 2);
    Drawn(kSoldier, 501, 230, 3);  // outside
    Drag(500, 400, 300, 200);      // from the lower right
    EXPECT_EQ((Group{1, 2}), Selected());

    ForgetDrawn();
    Drawn(kCarrier, 310, 210, 4);
    Drag(300, 200, 500, 400);
    EXPECT_EQ((Group{4}), Selected());
}

TEST_F(Mouse, AltTakesTheWholeClassAndCtrlAllSoldiers) {
    Drawn(kSoldier, kX, kY, 1);
    Click(kAlt);
    EXPECT_EQ((Group{1, 3}), Selected());  // the other swordsman; not the enemy's
    Click(kCtrl);
    EXPECT_EQ((Group{1, 2, 3}), Selected());  // the bowman, too; the nearest first
}

TEST_F(Mouse, AClickOnABuildingOpensItsMenu) {
    layout::Building& building = world->buildings[1];
    building.art = BuildingType::SmallTower;
    building.owner = kPlayer;
    Drawn(kBuilding, kX, kY, 1);
    Click();
    EXPECT_EQ(1, g_selectedBuilding);
    EXPECT_EQ(kMenuBuildingInfo, world->ui_selection_mode);
    EXPECT_EQ(-1, g_currentSettlerGroup);

    RightClick();  // closes it
    EXPECT_EQ(0, g_selectedBuilding);
    EXPECT_EQ(0, world->ui_selection_mode);
    EXPECT_EQ((Ids{}), Commands());
}

TEST_F(Mouse, AClickOnNothingEndsTheSelection) {
    Drawn(kSoldier, kX, kY, 1);
    Click();
    ForgetDrawn();
    Click();
    EXPECT_EQ((Group{}), Selected());
    EXPECT_EQ(0, world->ui_selection_mode);
}

// --- commanding

TEST_F(Mouse, ARightClickSendsTheGroupOnceAndThenTheMove) {
    Drawn(kSoldier, kX, kY, 1);
    Click();
    ForgetDrawn();
    Drawn(kSoldier, kX, kY, 0x102);
    Click(kShift);
    RightClick();

    // player, group, the number of settlers and their numbers, the high byte first
    EXPECT_EQ((Bytes{0x21, static_cast<std::uint8_t>(CommandId::SetSettlerGroup), 12, 0, kPlayer, 0, 0, 2, 0, 1, 1, 2}),
              NextCommand());
    const Bytes move = NextCommand();
    ASSERT_EQ(12u, move.size());
    EXPECT_EQ(static_cast<std::uint8_t>(CommandId::MoveUnits), move[1]);
    EXPECT_EQ(kPlayer, move[4]);
    EXPECT_EQ(0, move[5]);
    EXPECT_EQ(world->last_search_x, move[6] << 8 | move[7]);
    EXPECT_EQ(world->last_search_y, move[8] << 8 | move[9]);
    EXPECT_EQ((Bytes{}), NextCommand());

    RightClick();
    EXPECT_EQ((Ids{CommandId::MoveUnits}), Commands());
}

TEST_F(Mouse, TheKeysHeldChooseTheWayToMove) {
    Drawn(kSoldier, kX, kY, 1);
    Click();
    RightClick();
    Commands();
    RightClick(kShift);
    EXPECT_EQ((Ids{CommandId::MoveUnitsMode1}), Commands());
    RightClick(kAlt);
    EXPECT_EQ((Ids{CommandId::MoveUnitsMode2}), Commands());
    RightClick(kCtrl);
    EXPECT_EQ((Ids{CommandId::MoveUnitsMode3}), Commands());
}

TEST_F(Mouse, ALongRightClickIsNoCommand) {
    Drawn(kSoldier, kX, kY, 1);
    Click();
    RightClick(0, 15);
    EXPECT_EQ((Ids{}), Commands());
    RightClick(0, 14);
    EXPECT_EQ((Ids{CommandId::SetSettlerGroup, CommandId::MoveUnits}), Commands());
}

TEST_F(Mouse, WhoHasLostCommandsNobody) {
    Drawn(kSoldier, kX, kY, 1);
    Click();
    g_gameOutcome = 0;
    RightClick();
    EXPECT_EQ((Ids{}), Commands());
}

// --- places on the screen

TEST_F(Mouse, ThePlaceUnderTheMouseFollowsTheGrid) {
    // a tile is 16 pixels wide; two rows are 18 pixels high and one tile to the right
    world->TileAtScreenPoint(kX, kY);
    const std::int32_t x = world->last_search_x;
    const std::int32_t y = world->last_search_y;
    world->TileAtScreenPoint(kX + 16 * 3, kY);
    EXPECT_EQ(x + 3, world->last_search_x);
    EXPECT_EQ(y, world->last_search_y);
    world->TileAtScreenPoint(kX, kY + 18 * 2);
    EXPECT_EQ(x + 2, world->last_search_x);
    EXPECT_EQ(y + 4, world->last_search_y);
    world->camera_drawn_x += 32;
    world->TileAtScreenPoint(kX, kY);
    EXPECT_EQ(x + 2, world->last_search_x);

    // everything 36 pixels higher: the same point shows a place two double rows further down
    world->camera_drawn_x -= 32;
    for (std::uint32_t k = 0; k < kSize * layout::kMapRowTiles; ++k) {
        (&world->tiles[0][0] + k)->height = 36;
    }
    world->TileAtScreenPoint(kX, kY);
    EXPECT_EQ(x + 2, world->last_search_x);
    EXPECT_EQ(y + 4, world->last_search_y);
}

TEST_F(Mouse, TheSidebarIsNoPlaceOnTheMap) {
    world->last_search_x = -5;
    world->TileAtScreenPoint(135, kY);
    EXPECT_EQ(-5, world->last_search_x);
}

TEST_F(Mouse, TheNearestDrawnObjectIsPicked) {
    Drawn(kSoldier, 410, 300, 11);
    Drawn(kSoldier, 405, 300, 12);
    world->PickHitArea(kX, kY);
    EXPECT_EQ(12, world->last_search_x);
    world->PickHitArea(450, 300);  // 40 from the first
    EXPECT_EQ(11, world->last_search_x);
    world->PickHitArea(455, 300);  // 45 from it: 2025 is more than 2000
    EXPECT_EQ(0, world->last_search_x);
}

TEST_F(Mouse, TheCameraStaysOnTheMap) {
    world->CenterCameraOnTile(0, 0);
    EXPECT_EQ(0, world->camera_y);
    world->camera_x = -1;
    world->ClampCamera();
    EXPECT_EQ(0, world->camera_x);
    world->camera_x = 100000;
    world->camera_y = 100000;
    world->ClampCamera();
    EXPECT_EQ(64 * 24 - 504 + 359, world->camera_x);
    EXPECT_EQ(64 * 9 - 504 + 374, world->camera_y);  // (the view's width here too, as in the original)
}

// --- the numbered groups

TEST_F(Mouse, ASettlerIsInOneNumberedGroupOnly) {
    SettlerGroups& groups = GlobalSettlerGroups();
    groups.counts[3] = 3;
    groups.lists[3][0] = 1;
    groups.lists[3][1] = 2;
    groups.lists[3][2] = 3;
    thread.RemoveSettlerFromGroups(2, 0);  // (the selection takes nobody out of a group)
    EXPECT_EQ(3, groups.counts[3]);
    thread.RemoveSettlerFromGroups(2, 4);
    EXPECT_EQ(2, groups.counts[3]);
    EXPECT_EQ(1, groups.lists[3][0]);
    EXPECT_EQ(3, groups.lists[3][1]);
}

TEST_F(Mouse, AGroupsSecondCallMovesTheCameraToIt) {
    SettlerGroups& groups = GlobalSettlerGroups();
    groups.counts[3] = 3;
    groups.lists[3][0] = 1;  // at 20, 24 and the enemy's at 28, which doesn't count
    groups.lists[3][1] = 3;
    groups.lists[3][2] = 5;
    const std::int32_t before = world->camera_x;
    thread.SelectSettlerGroup(3);
    EXPECT_EQ(3, g_currentSettlerGroup);
    EXPECT_EQ(before, world->camera_x);
    thread.SelectSettlerGroup(3);
    const std::int32_t after = world->camera_x;
    EXPECT_NE(before, after);
    world->CenterCameraOnTile(22, 20);
    EXPECT_EQ(world->camera_x, after);

    thread.SelectSettlerGroup(4);  // empty
    EXPECT_EQ(3, g_currentSettlerGroup);
}

TEST_F(Mouse, AGroupOfOneTypeHasItsOwnMenu) {
    SettlerGroups& groups = GlobalSettlerGroups();
    g_currentSettlerGroup = 0;
    const auto menuOf = [&](SettlerType first, SettlerType second) {
        world->settlers[1].art = first;
        world->settlers[2].art = second;
        groups.counts[0] = 2;
        groups.lists[0][0] = 1;
        groups.lists[0][1] = 2;
        thread.UpdateGroupMenu(0);
        return world->ui_special_menu;
    };
    EXPECT_EQ(2, menuOf(SettlerType::Ferry, SettlerType::Ferry));
    EXPECT_EQ(3, menuOf(SettlerType::TradeShip, SettlerType::TradeShip));
    EXPECT_EQ(5, menuOf(SettlerType::Pioneer, SettlerType::Pioneer));
    EXPECT_EQ(6, menuOf(SettlerType::Geologist, SettlerType::Geologist));
    EXPECT_EQ(7, menuOf(SettlerType::Thief, SettlerType::Thief));
    EXPECT_EQ(0, menuOf(SettlerType::Thief, SettlerType::Geologist));
    EXPECT_EQ(0, menuOf(SettlerType::Mage, SettlerType::Mage));  // only a single mage has one
    groups.counts[0] = 1;
    thread.UpdateGroupMenu(0);
    EXPECT_EQ(1, world->ui_special_menu);
}

TEST_F(Mouse, SettlersOfATypeAreTakenAroundTheScreensCentre) {
    thread.SelectSettlersOfType(static_cast<std::uint32_t>(SettlerType::Swordsman1), 1);
    EXPECT_EQ((Group{3}), Selected());  // the nearest to (30, 30)
    thread.SelectSettlersOfType(static_cast<std::uint32_t>(SettlerType::Swordsman1), 2);
    EXPECT_EQ((Group{3, 1}), Selected());
}

}  // namespace
}  // namespace s3re::game

// The numbers in the side panel (logic/prepare_draw_data.cpp, CLogicThread::PrepareDrawData 0x51f110): what the logic
// thread computes for the menu that is open. The places of the numbers are those of re/structs.md and of the comments
// there; the map is looked at around (30, 30).

#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/settler_types.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "game/graphics/draw_data_slot.h"
#include "game/layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/settlers/settler_groups.h"
#include "game/tables.h"
#include "tests/job_world.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

namespace s3re::game {
namespace {

using Numbers = std::vector<std::int32_t>;

constexpr std::int32_t kMenuBuild = 1;
constexpr std::int32_t kMenuGoods = 2;
constexpr std::int32_t kMenuSettlers = 3;
constexpr std::int32_t kMenuBuilding = 4;
constexpr std::int32_t kMenuGroup = 5;
constexpr std::int32_t kMenuPlayers = 6;
constexpr std::int32_t kMenuObjectives = 11;

class Panel : public JobWorld {
protected:
    Panel() {
        thread.world.reset(world.get());
        event_.Create(nullptr, 0, 0, nullptr);
        thread.draw_slot = &slot_;
        thread.draw_event = &event_;
        world->local_player = kPlayer;
        world->map_effects.SetMapSize(kSize, 200);
        world->players[kPlayer].active = 1;
        world->players[kPlayer].race = Race::Egyptian;
        g_screenWidth = 504;
        g_screenHeight = 480;
        world->CenterCameraOnTile(30, 30);
        g_currentSettlerGroup = 0;
        GlobalSettlerGroups() = {};
        g_selectedBuilding = 0;
        g_showBuildCosts = 0;
        // (the panel's order of the goods is the game's own; here simply by number)
        for (std::int8_t i = 0; i < 36; ++i) {
            SetTable(g_panelGoods, static_cast<std::size_t>(i), {static_cast<std::int8_t>(i + 1)});
        }
    }
    ~Panel() noexcept override {
        static_cast<void>(thread.world.release());
        thread.draw_slot = nullptr;
        thread.draw_event = nullptr;
        g_selectedBuilding = 0;
        g_showBuildCosts = 0;
        g_currentSettlerGroup = -1;
    }

    // Draws the menu; the number of numbers it has.
    std::uint32_t Open(std::int32_t menu, std::int32_t special = 0) {
        world->ui_selection_mode = menu;
        world->ui_special_menu = special;
        world->refresh_ui = 1;
        thread.PrepareDrawData(true);
        return thread.panel_value_count;
    }
    Numbers Shown(std::uint32_t first, std::uint32_t count) const {
        return {thread.panel_values + first, thread.panel_values + first + count};
    }

    layout::Building& Build(BuildingType type, std::uint8_t owner = kPlayer) {
        layout::Building& building = world->buildings[++world->building_high_water];
        building = {};
        building.owner = owner;
        building.art = type;
        building.race = Race::Egyptian;
        building.x = building.door_x = 30;
        building.y = building.door_y = 30;
        return building;
    }
    void Settlers(std::uint32_t count, SettlerType type, std::uint8_t owner = kPlayer) {
        for (std::uint32_t k = 0; k < count; ++k) {
            const std::uint32_t number = world->settler_high_water + 1;
            PutSettler(number, type, owner, number, 50, SettlerJob::UnitIdle);
        }
    }

    CLogicThread thread;

private:
    DrawDataSlot slot_;
    framework::CEvent event_;
};

TEST_F(Panel, TheCensusCountsByTrade) {
    Settlers(3, SettlerType::Carrier);
    Settlers(2, SettlerType::Digger);
    Settlers(1, SettlerType::Builder);
    Settlers(4, SettlerType::Farmer);
    Settlers(1, SettlerType::Miner);
    Settlers(2, SettlerType::Swordsman1);
    Settlers(1, SettlerType::Swordsman3);
    Settlers(1, SettlerType::Bowman2);
    Settlers(1, SettlerType::Pikeman1);
    Settlers(1, SettlerType::Mage);
    Settlers(1, SettlerType::Thief);
    Settlers(2, SettlerType::Donkey);  // neither civilians nor soldiers
    Settlers(5, SettlerType::Carrier, kEnemy);
    world->players[kPlayer].population_limit = 77;
    world->ui_2d2a0 = 1;  // the first page

    EXPECT_EQ(19u, Open(kMenuSettlers));
    EXPECT_EQ((Numbers{18, 13, 5}), Shown(3, 3));    // all, civilians, soldiers
    EXPECT_EQ((Numbers{3, 2, 1, 5}), Shown(6, 4));   // carriers, diggers, builders, the other workers
    EXPECT_EQ((Numbers{3, 1, 1}), Shown(10, 3));     // swordsmen, bowmen, pikemen
    EXPECT_EQ((Numbers{1, 0, 1, 0}), Shown(13, 4));  // mages, geologists, thieves, pioneers
    EXPECT_EQ((Numbers{77, 2}), Shown(17, 2));       // the limit, donkeys
}

TEST_F(Panel, TheBarracksPageShowsWhatIsReady) {
    world->ui_2d2a0 = 3;
    layout::Building& barracks = Build(BuildingType::Barracks);
    world->area_high_water = 1;
    // five swords, two of them for recruits on their way; one bow, which a recruit gets; two recruits without a spear
    barracks.piles[0] = 1;
    barracks.piles[1] = 2;
    barracks.piles[2] = 3;
    world->piles[1].amount = 5;
    world->piles[2].amount = 1;
    world->piles[3].amount = 0;
    barracks.recruiting.recruits[0] = 2;
    barracks.recruiting.recruits[1] = 1;
    barracks.recruiting.recruits[2] = 2;
    world->areas[kArea].counters_242[0] = 10;
    world->areas[kArea].setting_241 = 9;
    layout::Player& player = world->players[kPlayer];
    player.soldier_strength = 192;  // of 256
    player.mana_total = 50;
    player.promotion_cost = 200;

    EXPECT_EQ(16u, Open(kMenuSettlers));
    EXPECT_EQ((Numbers{1, 0, 1}), Shown(0, 3));     // an area in view: number 1
    EXPECT_EQ((Numbers{10, 10, 10}), Shown(3, 3));  // level 0, and no mana for a promotion
    EXPECT_EQ((Numbers{3, 0, 0}), Shown(6, 3));
    EXPECT_EQ((Numbers{12, 1, 2, 9}), Shown(10, 4));
    EXPECT_EQ((Numbers{75, 25}), Shown(14, 2));  // the strength and the mana in percent

    player.mana_total = 400;
    player.soldier_levels[0] = 1;
    Open(kMenuSettlers);
    EXPECT_EQ((Numbers{11, 0, 0}), Shown(3, 3));  // the others first
    EXPECT_EQ((Numbers{100}), Shown(15, 1));
    player.promotion_cost = -1;  // nothing left to promote
    Open(kMenuSettlers);
    EXPECT_EQ((Numbers{0}), Shown(15, 1));
}

TEST_F(Panel, TheGoodsOfThePlayerAndOfTheArea) {
    world->players[kPlayer].goods[1] = 11;
    world->players[kPlayer].goods[36] = 36;
    world->ui_2d290[0] = 1;
    EXPECT_EQ(72u, Open(kMenuGoods));
    EXPECT_EQ((Numbers{11, 0}), Shown(0, 2));
    EXPECT_EQ((Numbers{36}), Shown(35, 1));
    // who may have what: Egyptians have gems and beer, no wine
    EXPECT_EQ((Numbers{1}), Shown(36u + Value(Good::Gems) - 1, 1));
    EXPECT_EQ((Numbers{1}), Shown(36u + Value(Good::Beer) - 1, 1));
    EXPECT_EQ((Numbers{0}), Shown(36u + Value(Good::Wine) - 1, 1));

    // the tools and weapons page: orders and shares, goods 13, 12, 15 ... 20
    world->areas[kArea].goods_ordered[13] = 7;
    world->areas[kArea].goods_share[20] = 8;
    world->ui_2d290[0] = 2;
    EXPECT_EQ(23u, Open(kMenuGoods));
    EXPECT_EQ((Numbers{7, 0}), Shown(3, 2));
    EXPECT_EQ((Numbers{8}), Shown(22, 1));

    world->areas[kArea].transport_rank[35] = 5;
    world->areas[kArea].goods_stored[0] = 1;
    world->ui_2d290[0] = 4;
    EXPECT_EQ(75u, Open(kMenuGoods));
    EXPECT_EQ((Numbers{5, 1}), Shown(38, 2));
}

TEST_F(Panel, WithoutAnOwnAreaInView) {
    world->areas[kArea].player = kEnemy;
    world->ui_2d2a0 = 2;
    EXPECT_EQ(1u, Open(kMenuSettlers));
    EXPECT_EQ((Numbers{0}), Shown(0, 1));
}

TEST_F(Panel, TheBuildMenuCountsBuildingsAndSites) {
    g_showBuildCosts = 1;
    Build(BuildingType::Woodcutter);
    Build(BuildingType::Woodcutter);
    Build(BuildingType::Woodcutter).buildup = 3;
    Build(BuildingType::Woodcutter, kEnemy);
    Build(BuildingType::GemMine);         // an Egyptian's eleventh place ...
    Build(BuildingType::CharcoalBurner);  // ... where the Romans have this
    world->ui_selection_param1 = 1;
    EXPECT_EQ(24u, Open(kMenuBuild));
    EXPECT_EQ((Numbers{2, 0}), Shown(0, 2));
    EXPECT_EQ((Numbers{1, 0, 1}), Shown(10, 3));

    Build(BuildingType::BallistaWorkshop);
    world->ui_selection_param1 = 3;
    Open(kMenuBuild);
    EXPECT_EQ((Numbers{1}), Shown(5, 1));
}

TEST_F(Panel, ASiteShowsWhatIsMissing) {
    layout::Building& site = Build(BuildingType::SmallTower);
    site.buildup = 1;
    site.site.boards_missing = 6;
    site.site.stones_missing = 4;
    site.piles[0] = 1;
    world->piles[1].amount = 2;
    site.input_amount[2] = 40;  // the earth to move
    layout::PlayerSiteCache& heights = world->site_cache[kPlayer][0];
    heights.valid = 1;
    heights.grid[0] = 10;  // (15, 15): still at 0
    world->tiles[16][15].height = 7;
    heights.grid[31] = 2;  // (16, 15): 5 too high
    g_selectedBuilding = 1;

    EXPECT_EQ(10u, Open(kMenuBuilding));
    EXPECT_EQ((Numbers{static_cast<std::int32_t>(Value(BuildingType::SmallTower)), kPlayer}), Shown(0, 2));
    EXPECT_EQ((Numbers{4, 4, -1, -1}), Shown(4, 4));
    EXPECT_EQ((Numbers{100 - 15 * 100 / 40}), Shown(9, 1));
}

TEST_F(Panel, AMineShowsHowOftenItFoundSomething) {
    layout::Building& mine = Build(BuildingType::CoalMine);
    mine.worker = 1;
    mine.production.digs = 20;
    mine.work_x = 0x8001;
    mine.work_y = 0x0007;
    g_selectedBuilding = 1;
    EXPECT_EQ(11u, Open(kMenuBuilding));
    EXPECT_EQ((Numbers{25}), Shown(10, 1));
    mine.worker = 0;
    Open(kMenuBuilding);
    EXPECT_EQ((Numbers{0}), Shown(10, 1));
}

TEST_F(Panel, ATowerShowsItsGarrison) {
    layout::Building& tower = Build(BuildingType::LargeTower);
    Settlers(1, SettlerType::Swordsman2);
    Settlers(1, SettlerType::Bowman1);
    Settlers(1, SettlerType::Pikeman1);
    tower.garrison = 1;
    world->settlers[1].next = 2;
    world->settlers[2].next = 3;
    world->settlers[3].next = 0;
    tower.military.class1_coming = 1;
    tower.military.class1_wanted = 4;
    tower.military.class2_wanted = 2;
    g_selectedBuilding = 1;

    constexpr std::int32_t kComing = 0xff;
    constexpr std::int32_t kWanted = 0xfe;
    EXPECT_EQ(23u, Open(kMenuBuilding));
    EXPECT_EQ((Numbers{static_cast<std::int32_t>(Value(SettlerType::Swordsman2)),
                       static_cast<std::int32_t>(Value(SettlerType::Pikeman1)), kComing, kWanted, 0, 0}),
              Shown(13, 6));
    EXPECT_EQ((Numbers{static_cast<std::int32_t>(Value(SettlerType::Bowman1)), kWanted, 0, 0}), Shown(19, 4));
}

TEST_F(Panel, AWorkshopShowsWhatItWaitsFor) {
    layout::Building& workshop = Build(BuildingType::BallistaWorkshop);
    workshop.piles[0] = 1;
    world->piles[1].amount = 3;
    workshop.workshop.wanted[0] = 2;  // has more than it needs
    workshop.workshop.wanted[1] = 4;
    workshop.workshop.state = 0x21;
    g_selectedBuilding = 1;
    EXPECT_EQ(8u, Open(kMenuBuilding, 14));
    EXPECT_EQ((Numbers{0, 4, 0, 0x21}), Shown(4, 4));
}

TEST_F(Panel, AGroupIsCountedByTypeAndLevel) {
    Settlers(2, SettlerType::Swordsman1);
    Settlers(1, SettlerType::Bowman3);
    Settlers(1, SettlerType::Thief);
    Settlers(1, SettlerType::Catapult);
    world->settlers[5].slot = 3;
    SettlerGroups& groups = GlobalSettlerGroups();
    groups.counts[0] = 5;
    for (std::uint16_t k = 0; k < 5; ++k) {
        groups.lists[0][k] = static_cast<std::uint16_t>(k + 1);
    }
    EXPECT_EQ(21u, Open(kMenuGroup));
    EXPECT_EQ((Numbers{2, 0, 0, 0, 0, 1, 0, 0, 0}), Shown(0, 9));
    EXPECT_EQ((Numbers{0, 0, 1, 0, 1, 3}), Shown(9, 6));
}

TEST_F(Panel, ThePlayersMenuKnowsWhoReadsTheChat) {
    const auto readers = [&](std::uint8_t own, std::uint8_t ally, std::uint8_t enemy) {
        world->players[kPlayer].chat_recipient = own;
        world->players[3].chat_recipient = ally;
        world->players[kEnemy].chat_recipient = enemy;
        Open(kMenuPlayers);
        return thread.panel_values[60];
    };
    world->players[3].active = 1;
    world->players[3].team = world->players[kPlayer].team;
    world->players[kEnemy].active = 1;
    EXPECT_EQ(0, readers(1, 1, 1));  // everybody
    EXPECT_EQ(1, readers(1, 1, 0));  // the team
    EXPECT_EQ(2, readers(1, 0, 0));  // a choice of one's own
    EXPECT_EQ(2, readers(1, 0, 1));
    EXPECT_EQ((Numbers{1, 2, 1}), Shown(3u * kEnemy, 3));  // active, team, reads
}

TEST_F(Panel, TheObjectivesCompareTheTeams) {
    for (std::uint8_t k = 0; k < 7; ++k) {
        world->objectives[k] = static_cast<std::uint8_t>(k + 1);
    }
    world->players[kPlayer].goods[1] = 4;
    world->players[kEnemy].active = 1;
    world->players[kEnemy].goods[1] = 9;
    EXPECT_EQ(31u, Open(kMenuObjectives));
    EXPECT_EQ((Numbers{4, 4, 0, 9}), (Numbers{Shown(0, 1)[0], Shown(7, 1)[0], Shown(14, 1)[0], Shown(15, 1)[0]}));
    world->players[3].active = 1;  // an ally
    world->players[3].team = world->players[kPlayer].team;
    world->players[3].goods[1] = 2;
    Open(kMenuObjectives);
    EXPECT_EQ((Numbers{4, 6, 1, 9}), (Numbers{Shown(0, 1)[0], Shown(7, 1)[0], Shown(14, 1)[0], Shown(15, 1)[0]}));
    EXPECT_EQ((Numbers{1, 7}), (Numbers{Shown(22, 1)[0], Shown(28, 1)[0]}));
}

// --- the statistics' curve (0x4ff550)

class Chart : public Panel {
protected:
    Chart() {
        world->InitStatisticsKernel();
        // the axis: tops of 5, 20 and 100 (16.16 numbers), each with four marks
        SetTable(g_chartAxisScales, 0, {5 << 16, 1 << 16, 2 << 16, 3 << 16, 4 << 16});
        SetTable(g_chartAxisScales, 5, {20 << 16, 4 << 16, 8 << 16, 12 << 16, 16 << 16});
        SetTable(g_chartAxisScales, 10, {100 << 16, 20 << 16, 40 << 16, 60 << 16, 80 << 16});
    }
};

TEST_F(Chart, SpreadsASampleOverItsNeighbours) {
    world->statistics[kPlayer][3][100] = 10;
    world->BuildStatisticsChart(kPlayer, 3);
    // the weights 3 6 8 9 9 10 10 10 9 9 8 6 3
    EXPECT_EQ(0, world->chart[93]);
    EXPECT_EQ(30, world->chart[94]);
    EXPECT_EQ(60, world->chart[95]);
    EXPECT_EQ(100, world->chart[100]);
    EXPECT_EQ(30, world->chart[106]);
    EXPECT_EQ(0, world->chart[107]);
    EXPECT_EQ(500, world->chart_max);  // the lowest axis has a fixed top
}

TEST_F(Chart, AnEvenHistoryIsALevelLine) {
    for (std::uint8_t& sample : world->statistics[kPlayer][3]) {
        sample = 20;
    }
    world->BuildStatisticsChart(kPlayer, 3);
    EXPECT_EQ(2000, world->chart[0]);  // the newest end has fewer neighbours, which is made up for
    EXPECT_EQ(2000, world->chart[3]);
    EXPECT_EQ(2000, world->chart[128]);
    EXPECT_EQ(20 * 55, world->chart[255]);  // the oldest isn't: the weights 3 to 10 and the middle one
    EXPECT_EQ(2000, world->chart_axis[0]);  // just fits
    EXPECT_EQ(400, world->chart_axis[1]);
    world->statistics[kPlayer][3][128] = 30;
    world->BuildStatisticsChart(kPlayer, 3);
    EXPECT_EQ(10000, world->chart_axis[0]);
}

TEST_F(Chart, ASampleStopsAtAHundred) {
    world->AddStatistic(kPlayer, 3, 60);
    world->AddStatistic(kPlayer, 3, 60);
    EXPECT_EQ(100, world->statistics[kPlayer][3][0]);
    world->ShiftStatistics();
    EXPECT_EQ(0, world->statistics[kPlayer][3][0]);
    EXPECT_EQ(100, world->statistics[kPlayer][3][1]);
}

TEST_F(Panel, AStorehousesChosenGoodOrTheAreasStock) {
    layout::Building& storehouse = Build(BuildingType::Storehouse);
    world->areas[kArea].goods_stored[1] = 12;
    world->areas[kArea].goods_stored[36] = 5;
    storehouse.pile_ring = 0xff;  // for every good
    g_selectedBuilding = 1;
    EXPECT_EQ(75u, Open(kMenuBuilding, 18));
    EXPECT_EQ((Numbers{1, Value(Race::Egyptian), 0xff}), Shown(0, 3));
    EXPECT_EQ((Numbers{1}), Shown(3u + Value(Good::Gems) - 1, 1));  // Egyptians have gems
    EXPECT_EQ((Numbers{0}), Shown(3u + Value(Good::Wine) - 1, 1));  // and no wine
    EXPECT_EQ((Numbers{12, 0}), Shown(39, 2));
    EXPECT_EQ((Numbers{5}), Shown(39 + 35, 1));

    storehouse.pile_ring = Value(Good::Gems);
    SetTable(g_panelGoodsPosition, Value(Good::Gems), {9});
    EXPECT_EQ(39u, Open(kMenuBuilding, 18));
    EXPECT_EQ((Numbers{9}), Shown(2, 1));  // where the panel marks it
}

}  // namespace
}  // namespace s3re::game

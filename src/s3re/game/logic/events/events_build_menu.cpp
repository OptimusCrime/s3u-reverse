// CLogicThread::ProcessEvents (0x00524fa0), part: menu 1, the build menu
// (0x526e14..0x528a38).
//
// Purpose: the build menu of the side panel. Four tabs (rows 11..18)
// choose the page (world ui_selection_param1: 1 production, 2 food,
// 3 military, 4 residences, trade and temples; drawn by
// panel_build_menu.cpp). Each page shows up to twelve building pictures
// in two columns, rows of 10 cells every 12 cells from row 22; a click on
// one chooses that building for placing: ui_selection_param2 = the item
// (1..12, the drawer's marker), ui_cursor_mode = the building type, then
// a new search generation (NextSearchGeneration) and the selection is
// cleared. Some items exist for one race only (the local player's), and
// in campaign mission 55 the forester can't be chosen. On the hover event
// a button sets its tooltip (mostly "8:<building type>"; a few Amazon
// items show another building's text, kept as the original has them).
//
// The original is one block per button (61 of them); here they are the
// table kButtons, checked in the original's order (the buttons don't
// overlap, so at most one acts).

#include "game/logic/logic_thread_layout.h"
#include "game/world.h"
#include "game/logic/events/process_events.h"

#include "game/enums/buildings.h"
#include "game/enums/races.h"
#include "game/globals.h"

namespace s3re::game::events {

namespace {

constexpr std::int32_t kMenuBuild = 1;
constexpr std::int32_t kTab = 0;       // Button::page of the four page tabs (on every page)
constexpr std::int32_t kAnyRace = -1;  // Button::race of the items every race has
// The campaign mission in which the forester (page 1, item 4) is not
// offered (the drawer greys it out, panel_build_menu.cpp).
constexpr std::int32_t kNoForesterMission = 55;

constexpr std::int32_t kLastColumn = 39;
constexpr std::int32_t kLeftColumn = 1, kLeftColumnEnd = 19, kRightColumn = 21;
constexpr std::int32_t kTabFirstRow = 11, kTabLastRow = 18;
constexpr std::int32_t kItemFirstRow = 22, kItemRowStep = 12, kItemRows = 10;

struct Button {
    std::int32_t page;          // the page it is on (kTab: a tab)
    std::int32_t race;          // only for this race of the local player (kAnyRace: all)
    bool notInMission55;        // not offered in kNoForesterMission
    std::int32_t firstColumn, lastColumn, firstRow, lastRow;
    std::int32_t value;         // a tab: the page it opens; an item: its number 1..12
    BuildingType building;      // an item: the building it chooses (ui_cursor_mode)
    std::uint32_t tooltip;      // the text index (group 8) of the hover event
};

constexpr std::int32_t kAll = kAnyRace;
constexpr std::int32_t kRoman = static_cast<std::int32_t>(Race::Roman);
constexpr std::int32_t kEgyptian = static_cast<std::int32_t>(Race::Egyptian);
constexpr std::int32_t kAsian = static_cast<std::int32_t>(Race::Asian);
constexpr std::int32_t kAmazon = static_cast<std::int32_t>(Race::Amazon);

constexpr Button Tab(std::int32_t firstColumn, std::int32_t lastColumn, std::int32_t page, std::uint32_t tooltip) {
    return {kTab, kAnyRace, false, firstColumn, lastColumn, kTabFirstRow, kTabLastRow, page, BuildingType::None,
            tooltip};
}
// An item in the left / right column of picture row `row` (0..5).
constexpr Button Left(std::int32_t page, std::int32_t race, std::int32_t row, std::int32_t item, BuildingType building,
                      std::uint32_t tooltip, bool notInMission55 = false) {
    const std::int32_t first = kItemFirstRow + kItemRowStep * row;
    return {page, race, notInMission55, kLeftColumn, kLeftColumnEnd, first, first + kItemRows - 1, item, building,
            tooltip};
}
constexpr Button Right(std::int32_t page, std::int32_t race, std::int32_t row, std::int32_t item,
                       BuildingType building, std::uint32_t tooltip, bool notInMission55 = false) {
    const std::int32_t first = kItemFirstRow + kItemRowStep * row;
    return {page, race, notInMission55, kRightColumn, kLastColumn, first, first + kItemRows - 1, item, building,
            tooltip};
}

using B = BuildingType;

// In the original's order.
constexpr Button kButtons[] = {
    Tab(0, 9, 1, 0x4d),  // 0x526e20..0x526f8a: the page tabs
    Tab(10, 19, 2, 0x4e),
    Tab(20, 29, 3, 0x4f),
    Tab(30, kLastColumn, 4, 0x50),
    // 0x526f8a..0x5276ef: page 1, production
    Left(1, kAll, 0, 1, B::Woodcutter, 0x02),
    Right(1, kAll, 0, 2, B::Sawmill, 0x04),
    Left(1, kAll, 1, 3, B::Stonecutter, 0x03),
    Right(1, kAll, 1, 4, B::Forester, 0x05, true),
    Left(1, kAll, 2, 5, B::IronMine, 0x09),
    Right(1, kAll, 2, 6, B::IronSmelter, 0x0b),
    Left(1, kAll, 3, 7, B::GoldMine, 0x08),
    Right(1, kAll, 3, 8, B::GoldSmelter, 0x0a),
    Left(1, kAll, 4, 9, B::CoalMine, 0x07),
    Right(1, kAll, 4, 10, B::Toolsmith, 0x0c),
    Left(1, kRoman, 5, 11, B::CharcoalBurner, 0x27),
    Left(1, kAmazon, 5, 11, B::AmazonSulfurMine, 0x1d),  // the sulfur mine's text
    Left(1, kEgyptian, 5, 11, B::GemMine, 0x25),
    Left(1, kAsian, 5, 11, B::SulfurMine, 0x1d),
    Right(1, kAsian, 5, 12, B::PowderMaker, 0x28),
    Right(1, kAmazon, 5, 12, B::GemMine, 0x25),
    // 0x5276ef..0x527d7b: page 2, food
    Left(2, kAll, 0, 1, B::Fishery, 0x19),
    Right(2, kAll, 0, 2, B::Farm, 0x18),
    Left(2, kAll, 1, 3, B::PigFarm, 0x17),
    Right(2, kAll, 1, 4, B::Mill, 0x11),
    Left(2, kAll, 2, 5, B::Slaughterhouse, 0x15),
    Right(2, kAll, 2, 6, B::Bakery, 0x14),
    Left(2, kAll, 3, 7, B::Waterworks, 0x1e),
    Right(2, kAll, 3, 8, B::DonkeyFarm, 0x31),
    Left(2, kRoman, 4, 9, B::Vineyard, 0x0e),
    Left(2, kAmazon, 4, 9, B::Apiary, 0x15f),
    Left(2, kEgyptian, 4, 9, B::Brewery, 0x26),
    Left(2, kAsian, 4, 9, B::Distillery, 0x16),
    Right(2, kAsian, 4, 10, B::RiceFarm, 0x24),
    Right(2, kAmazon, 4, 10, B::Meadery, 0x160),
    // 0x527d7b..0x5282ed: page 3, military
    Left(3, kAll, 0, 1, B::SmallTower, 0x0f),
    Right(3, kAll, 0, 2, B::LargeTower, 0x10),
    Left(3, kAll, 1, 3, B::Castle, 0x12),
    Right(3, kAll, 1, 4, B::LookoutTower, 0x06),
    Left(3, kAll, 2, 5, B::Weaponsmith, 0x0d),
    Right(3, kRoman, 2, 6, B::CatapultWorkshop, 0x1f),
    Right(3, kEgyptian, 2, 6, B::BallistaWorkshop, 0x2f),
    Right(3, kAsian, 2, 6, B::CannonWorkshop, 0x30),
    Right(3, kAmazon, 2, 6, B::LargeGong, 0x15e),
    Left(3, kAll, 3, 7, B::Barracks, 0x13),
    Right(3, kAll, 3, 8, B::Shipyard, 0x20),
    Left(3, kAll, 4, 9, B::Hospital, 0x23),
    // 0x5282ed..0x528a32: page 4, residences, storehouse, trade, temples
    Left(4, kAll, 0, 1, B::SmallResidence, 0x1a),
    Right(4, kAll, 0, 2, B::MediumResidence, 0x1b),
    Left(4, kAll, 1, 3, B::LargeResidence, 0x1c),
    Right(4, kAll, 1, 4, B::Storehouse, 0x01),
    Left(4, kAll, 2, 5, B::Marketplace, 0x22),
    Right(4, kAll, 2, 6, B::Harbour, 0x21),
    Left(4, kRoman, 3, 7, B::SmallTemple, 0x2c),
    Left(4, kEgyptian, 3, 7, B::Sphinx, 0x2a),
    Left(4, kAsian, 3, 7, B::SmallPagoda, 0x2e),
    Left(4, kAmazon, 3, 7, B::AmazonSmallTemple, 0x2c),   // the Roman small temple's text
    Right(4, kAmazon, 3, 8, B::AmazonLargeTemple, 0x2b),  // the Roman large temple's text
    Left(4, kAmazon, 4, 9, B::Laboratory, 0x161),
    Right(4, kRoman, 3, 8, B::LargeTemple, 0x2b),
    Right(4, kEgyptian, 3, 8, B::Pyramid, 0x29),
    Right(4, kAsian, 3, 8, B::LargePagoda, 0x2d),
};

bool Hit(const Run& run, const Button& button) {
    return run.column >= button.firstColumn && run.column <= button.lastColumn && run.row >= button.firstRow &&
           run.row <= button.lastRow;
}

// The button's page, race and mission conditions (read from the world for
// each button, as the original does).
bool Offered(const Run& run, const Button& button) {
    CGameData* world = run.world();
    if (button.page != kTab && world->ui_selection_param1 != button.page) {
        return false;
    }
    if (button.race != kAnyRace && Value(world->players[world->local_player].race) != button.race) {
        return false;
    }
    return !(button.notInMission55 && g_campaignMission == kNoForesterMission);
}

void Act(Run& run, const Button& button) {
    Feedback(run);
    CGameData* world = run.world();
    if (button.page == kTab) {
        world->ui_selection_param1 = button.value;
        world->ui_selection_param2 = 0;
        world->refresh_ui = 1;
    } else {
        world->ui_selection_param2 = button.value;
        world->refresh_ui = 1;
        world->ui_cursor_mode = static_cast<std::int32_t>(button.building);
        world->NextSearchGeneration();
    }
    run.thread->ClearSelection();
}

}  // namespace

void BuildMenuClick(Run& run) {
    if (run.world()->ui_selection_mode != kMenuBuild) {
        return;
    }
    for (const Button& button : kButtons) {
        if (!Hit(run, button) || !Offered(run, button)) {
            continue;
        }
        if (run.Acting()) {
            Act(run, button);
        } else {
            run.thread->tooltip = Tooltip(button.tooltip);
        }
    }
}

}  // namespace s3re::game::events

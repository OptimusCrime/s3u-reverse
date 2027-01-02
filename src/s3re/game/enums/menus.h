#pragma once

// The side panel's menus: CGameData::ui_selection_mode, DrawDataView::panel_menu.

#include <cstdint>

namespace s3re::game {

constexpr int kMenuClosed = 0;
constexpr int kMenuBuild = 1;       // placing a building (with its selection parameters)
constexpr int kMenuStatistics = 2;  // an area's goods, tools and transport; its page: ui_2d290[0]
constexpr int kMenuSettlers = 3;    // its page: ui_2d2a0
constexpr int kMenuBuilding = 4;    // the selected building (g_selectedBuilding)
constexpr int kMenuSoldiers = 5;    // the selected group
constexpr int kMenuPlayers = 6;
constexpr int kMenuOptions = 7;  // saving, loading
constexpr int kMenuMessages = 8;
constexpr int kMenuPaused = 9;
constexpr int kMenu10 = 10;  // one text, as 12; nobody opens them as far as known
constexpr int kMenuObjectives = 11;
constexpr int kMenu12 = 12;

}  // namespace s3re::game

#pragma once

// The side panel's menus: CGameData::ui_selection_mode, DrawDataView::panel_menu.

#include <cstdint>

namespace s3re::game {

constexpr std::int32_t kMenuClosed = 0;
constexpr std::int32_t kMenuBuild = 1;       // placing a building (with its selection parameters)
constexpr std::int32_t kMenuStatistics = 2;  // an area's goods, tools and transport; its page: ui_2d290[0]
constexpr std::int32_t kMenuSettlers = 3;    // its page: ui_2d2a0
constexpr std::int32_t kMenuBuilding = 4;    // the selected building (g_selectedBuilding)
constexpr std::int32_t kMenuSoldiers = 5;    // the selected group
constexpr std::int32_t kMenuPlayers = 6;
constexpr std::int32_t kMenuOptions = 7;  // saving, loading
constexpr std::int32_t kMenuMessages = 8;
constexpr std::int32_t kMenuPaused = 9;
constexpr std::int32_t kMenu10 = 10;  // one text, as 12; nobody opens them as far as known
constexpr std::int32_t kMenuObjectives = 11;
constexpr std::int32_t kMenu12 = 12;

}  // namespace s3re::game

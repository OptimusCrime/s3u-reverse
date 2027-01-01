// The last step of starting a game, on the first step of the logic thread: resets the UI state in the world.

#include "game/debug_log.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/settlers/settler_groups.h"
#include "game/texts.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::int32_t kEffectMargin = 200;  // its second argument (pixels around the map)
constexpr std::int32_t kStartCursorMode = 6;
constexpr std::uint32_t kStartLandscapeStep = 13;
constexpr std::int32_t kObjectivesMenu = 11;  // ui_selection_mode with new game objectives

}  // namespace

// 0x4fce90: Puts the user interface state into its start state once the world of a new or loaded game is ready (nothing
// selected, no groups, the effect grid sized for the map).
std::uint32_t CGameData::FinishInitialising() {
    g_unk7dfd40 = 0;
    refresh_ui = 1;
    draw_flag_2d280 = 1;
    std::memset(&g_minimapSliceDirty.get(), 0, sizeof(g_minimapSliceDirty.get()));
    landscape_y = 0;
    last_search_x = -1;
    last_search_y = -1;
    ui_cursor_mode = kStartCursorMode;
    landscape_x = 0;
    landscape_step = kStartLandscapeStep;
    // +0x2d284 .. +0x2d2c8: selection mode and parameters, special menu, ...
    ui_selection_mode = 0;
    ui_selection_param1 = 0;
    ui_selection_param2 = 0;
    std::memset(ui_2d290, 0, sizeof(ui_2d290));
    ui_special_menu = 0;
    ui_2d29c = 0;
    ui_2d2a0 = 0;
    std::memset(ui_2d2a4, 0, sizeof(ui_2d2a4));
    notification_blink = 0;
    std::memset(ui_2d268, 0, sizeof(ui_2d268));
    g_hitAreaReadCount = 0;
    g_hitAreaDrawCount = 0;
    g_hitAreaReadHalf = 0;
    search_generation = 1;
    draw_call_counter = 0;
    g_dragSelecting = 0;
    g_lastMouseX = 0;
    g_lastMouseY = 0;
    jump_return_x = 0;
    jump_return_y = 0;
    jump_tick = 0;
    std::memset(&g_settlerGroupChanged.get(), 0, sizeof(g_settlerGroupChanged.get()));
    std::memset(GlobalSettlerGroups().counts, 0, sizeof(GlobalSettlerGroups().counts));
    g_currentSettlerGroup = 0;
    map_effects.SetMapSize(static_cast<std::int32_t>(map_size), kEffectMargin);
    chart_max = 0;
    if (objectives_enabled != 0) {
        ui_selection_mode = kObjectivesMenu;
    }
    DebugLog(texts::kGameDataInitialisingDone);
    return 0;
}

S3RE_METHOD(0x004fce90, CGameData::FinishInitialising);

}  // namespace s3re::game

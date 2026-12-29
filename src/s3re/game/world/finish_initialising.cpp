// CGameData::FinishInitialising (0x004fce90, was Logic_sub_4fce90; named
// after its DebugLog "*** GAMEDATA Initialising done"): () thiscall, called
// once by CLogicThread::Step on the first step (g_logicStartState 0xfa),
// after the world was loaded. Resets the UI state in the world and in
// S3.EXE's data:
//   - g_unk7dfd40, g_dragSelecting..3c = 0; refresh_ui = draw_flag_2d280 = 1;
//     the 64 minimap slice flags = 0;
//   - landscape_y = 0, landscape_x = 0, landscape_step = 13; last_search_x /
//     _y = -1; ui_cursor_mode = 6;
//   - the UI block ui_selection_mode .. notification_blink (+0x2d284 ..
//     +0x2d2c8), ui_2d268[3] and the notification jump fields (+0x2d314..) = 0;
//   - no hit areas (g_hitAreaReadCount / DrawCount / ReadHalf = 0);
//     search_generation = 1, draw_call_counter = 0;
//   - the ten settler groups empty and unchanged, group 0 current;
//   - MapEffects::SetMapSize(map size, 200) on the effect table;
//   - chart_max = 0; with new game objectives (objectives_enabled) the UI
//     starts in selection mode 11;
//   - DebugLog("*** GAMEDATA Initialising done").
// EAX not used (the caller ignores it).

#include "game/debug_log.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/settlers/settler_groups.h"
#include "game/texts.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacement called here (S3RE_CALL, game/call.h; environment/map_effects.cpp).

namespace {

constexpr std::int32_t kEffectMargin = 200;          // its second argument (pixels around the map)
constexpr std::int32_t kStartCursorMode = 6;
constexpr std::uint32_t kStartLandscapeStep = 13;
constexpr std::int32_t kObjectivesMenu = 11;          // ui_selection_mode with new game objectives

}  // namespace

// Purpose: Puts the user interface state into its start state once the
// world of a new or loaded game is ready (nothing selected, no groups, the
// effect grid sized for the map).
std::uint32_t __fastcall CGameData_FinishInitialising(CGameData* world, void*) {
    g_unk7dfd40 = 0;
    world->refresh_ui = 1;
    world->draw_flag_2d280 = 1;
    std::memset(&g_minimapSliceDirty.get(), 0, sizeof(g_minimapSliceDirty.get()));
    world->landscape_y = 0;
    world->last_search_x = -1;
    world->last_search_y = -1;
    world->ui_cursor_mode = kStartCursorMode;
    world->landscape_x = 0;
    world->landscape_step = kStartLandscapeStep;
    // +0x2d284 .. +0x2d2c8: selection mode and parameters, special menu, ...
    world->ui_selection_mode = 0;
    world->ui_selection_param1 = 0;
    world->ui_selection_param2 = 0;
    std::memset(world->ui_2d290, 0, sizeof(world->ui_2d290));
    world->ui_special_menu = 0;
    world->ui_2d29c = 0;
    world->ui_2d2a0 = 0;
    std::memset(world->ui_2d2a4, 0, sizeof(world->ui_2d2a4));
    world->notification_blink = 0;
    std::memset(world->ui_2d268, 0, sizeof(world->ui_2d268));
    g_hitAreaReadCount = 0;
    g_hitAreaDrawCount = 0;
    g_hitAreaReadHalf = 0;
    world->search_generation = 1;
    world->draw_call_counter = 0;
    g_dragSelecting = 0;
    g_lastMouseX = 0;
    g_lastMouseY = 0;
    world->jump_return_x = 0;
    world->jump_return_y = 0;
    world->jump_tick = 0;
    std::memset(&g_settlerGroupChanged.get(), 0, sizeof(g_settlerGroupChanged.get()));
    std::memset(GlobalSettlerGroups().counts, 0, sizeof(GlobalSettlerGroups().counts));
    g_currentSettlerGroup = 0;
    world->map_effects.SetMapSize(static_cast<std::int32_t>(world->map_size), kEffectMargin);
    world->chart_max = 0;
    if (world->objectives_enabled != 0) {
        world->ui_selection_mode = kObjectivesMenu;
    }
    GameDebugLog(texts::kGameDataInitialisingDone);
    return 0;
}

using WorldFn = decltype(&CGameData_FinishInitialising);
S3RE_HOOK(0x004fce90, CGameData_FinishInitialising, WorldFn, Original_CGameData_FinishInitialising,
          CGameData_FinishInitialising);

}  // namespace s3re::game

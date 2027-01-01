#pragma once

// The settings of the current game for a test: as the program starts with them.

#include "game/globals.h"
#include "game/ui/game_settings_layout.h"

#include <memory>

namespace s3re::game {

// Before a test that uses them and after it (they may hold an open file).
inline void RenewGameSettings() {
    std::destroy_at(&g_gameSettings);
    std::construct_at(&g_gameSettings);
}

}  // namespace s3re::game

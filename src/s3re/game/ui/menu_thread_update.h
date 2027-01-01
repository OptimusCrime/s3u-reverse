#pragma once

// Menus::CDrawThread::Update (0x00493880), the menu thread's per-frame
// update (menu_thread_update.cpp). The --load-save tooling goes around it
// (tooling/savegame_start.cpp).

#include "game/ui/menus_layout.h"

#include <cstdint>

namespace s3re::game {

// One frame of the menu thread: starts a `-map` startup map or plays the intro video when due, dispatches the menu
// events and queued screen messages, follows a lobby game that is starting, and redraws.
std::uint32_t MenuDrawThread_Update(menus::CDrawThread* self, std::uint32_t redraw);

// True only while Update makes its `-map` startup NewGame call. The --random-map tooling around NewGame
// (tooling/random_map_start.cpp) recognizes the call by it. Not game state: set and cleared around that one call on the
// menu thread.
bool IsStartupMapNewGameCall();

// The `-map` startup map alone, for the simulation without a window
bool StartGameFromStartMap(menus::CDrawThread* self);

}  // namespace s3re::game

#pragma once

// Menus::CDrawThread::Update (0x00493880), the menu thread's per-frame
// update (menu_thread_update.cpp). Its hook is installed by the --load-save
// tooling (tooling/savegame_start.cpp, S3RE_HOOK_ALWAYS), which calls the
// original in original mode and this otherwise.

#include "game/ui/menus_layout.h"

#include <cstdint>

namespace s3re::game {

// Purpose: one frame of the menu thread: starts a `-map` startup map or
// plays the intro video when due, dispatches the menu events and queued
// screen messages, follows a lobby game that is starting, and redraws.
std::uint32_t __fastcall MenuDrawThread_Update(menus::CDrawThread* self, void* edx, std::uint32_t redraw);

// True only while our Update makes its `-map` startup NewGame call (the
// original's call returns to 0x493a56). The --random-map tooling hook on
// NewGame (tooling/random_map_start.cpp) recognizes the call site by the
// return address in original mode and by this flag with our Update. Not game
// state: set and cleared around that one call on the menu thread.
bool IsStartupMapNewGameCall();

#ifdef S3RE_DIRECT_CALLS
// Step 1 of the update alone, for the simulation without a window
// (tooling/simulate.cpp): the new game from the startup map (`-map`). False
// when the game's CD is missing or the start was refused.
bool StartGameFromStartMap(menus::CDrawThread* self);
#endif

using MenuDrawThreadUpdateFn = std::uint32_t(__fastcall*)(menus::CDrawThread* self, void* edx,
                                                          std::uint32_t redraw);

}  // namespace s3re::game

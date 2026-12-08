#pragma once

// Menus::CDrawThread::Update (0x00493880), the menu thread's per-frame
// update (menu_thread_update.cpp). Its hook is installed by the --load-save
// tooling (tooling/savegame_start.cpp, S3RE_HOOK_UNVERIFIED_ALWAYS), which
// calls this only with --unverified and the original otherwise.

#include "game/ui/menus_layout.h"

#include <cstdint>

namespace s3re::game {

// Purpose: one frame of the menu thread: starts a `-map` startup map or
// plays the intro video when due, dispatches the menu events and queued
// screen messages, follows a lobby game that is starting, and redraws.
std::uint32_t __fastcall MenuDrawThread_Update(menus::CDrawThread* self, void* edx, std::uint32_t redraw);

using MenuDrawThreadUpdateFn = std::uint32_t(__fastcall*)(menus::CDrawThread* self, void* edx,
                                                          std::uint32_t redraw);

}  // namespace s3re::game

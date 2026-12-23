#pragma once

// The application (g_app) as a thread: the parent the game gives the threads
// it starts.

#include "game/framework/thread_layout.h"
#include "game/globals.h"

#include <cstdint>

namespace s3re::game::framework {

// The application's thread (its Win32::CThread virtual base), null without
// an application.
inline CThread* AppThread() { return g_app.get(); }

// The application's Win32::CMessagedThread part (CConsoleThread +0x0c): the
// other threads post their messages to the game's window loop through it.
// (A reference conversion: like the original, no null check.)
inline CMessagedThread* AppMessagedThread() {
    CMessagedThread& part = static_cast<CWindowedApp&>(*g_app.get());
    return &part;
}

}  // namespace s3re::game::framework

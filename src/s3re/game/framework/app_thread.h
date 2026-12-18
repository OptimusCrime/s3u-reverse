#pragma once

// The application (g_app) as a thread: the parent the game gives the threads
// it starts.

#include "game/framework/thread_layout.h"
#include "game/globals.h"

#include <cstdint>

namespace s3re::game::framework {

// The Win32::CThread virtual base of the application object, null without an
// application. The object is the game's CConsoleThread, whose vbptr is its
// second dword; the base's displacement is the vbtable's second entry.
inline void* AppThread() {
    CApplication* const app = g_app.get();
    if (app == nullptr) {
        return nullptr;
    }
    return VirtualBase<CThread>(&app->vbtable, 1);
}

// The application's Win32::CMessagedThread part (CConsoleThread +0x0c): the
// other threads post their messages to the game's window loop through it.
// (A reference conversion: like the original, no null check.)
inline CMessagedThread* AppMessagedThread() {
    CMessagedThread& part = static_cast<CWindowedApp&>(*g_app.get());
    return &part;
}

}  // namespace s3re::game::framework

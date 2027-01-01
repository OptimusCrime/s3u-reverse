#pragma once

// The application (g_app) as a thread: the parent the game gives the threads
// it starts.

#include "game/framework/thread_layout.h"
#include "game/globals.h"

#include <cstdint>

namespace s3re::game::framework {

// The application's thread, null without an application.
inline CThread* AppThread() { return g_app.get(); }

// The application as the receiver of thread messages: the other threads post theirs to the game's window loop through
// it. Not for use without an application.
inline CMessagedThread* AppMessagedThread() {
    CMessagedThread& part = static_cast<CWindowedApp&>(*g_app.get());
    return &part;
}

}  // namespace s3re::game::framework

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
    std::uint8_t* const app = g_app.get();
    if (app == nullptr) {
        return nullptr;
    }
    auto* const vbptr = reinterpret_cast<const std::int32_t* const*>(app + 4);  // raw-ok: the compiler's vbptr
    return app + 4 + (*vbptr)[1];
}

// The application's Win32::CMessagedThread part (CConsoleThread +0x0c): the
// other threads post their messages to the game's window loop through it.
inline CMessagedThread* AppMessagedThread() {
    constexpr std::size_t kMessagedThreadPart = 0x0c;
    return reinterpret_cast<CMessagedThread*>(g_app.get() + kMessagedThreadPart);
}

}  // namespace s3re::game::framework

#pragma once

// The application (g_app) as a thread: the parent the game gives the threads
// it starts.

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

}  // namespace s3re::game::framework

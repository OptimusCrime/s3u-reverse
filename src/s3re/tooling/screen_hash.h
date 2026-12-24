#pragma once

// Screen comparison for whole-game checks of drawing / menu output
// (screen_hash.cpp): a hash of what a DirectDraw surface shows, logged as a
// "screen:" line that a check script compares between the original and
// our code (tools/check_menus.py, tools/screen_lines.py).

#include <cstdint>

namespace s3re::game::menus { struct CDrawThread; }

namespace s3re::tooling {

struct ScreenHash {
    std::uint64_t hash = 0;  // FNV-1a 64 over the visible pixel bytes, row by row (no pitch padding)
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint32_t bits = 0;  // bits per pixel
};

// Hashes an IDirectDrawSurface (any interface version 1..7; locked
// read-only through IDirectDrawSurface7). False when it can't be locked.
// When `dumpPath` is not null, the picture is also written there as a
// 24-bit BMP (16-bit RGB 565 and 32-bit surfaces).
bool HashDirectDrawSurface(void* surface, ScreenHash* out, const char* dumpPath = nullptr);

// Hashes what the menus drew last: the menu drawer's back surface
// (Menus::priv::CDrawer +0x90, a COffscreenSurface the menus are drawn into;
// without the cursor, which is an overlay or the Windows cursor). `thread`
// is the Menus::CDrawThread. Logs "screen: <label> <hash> <w>x<h>x<bits>"
// (or "screen: <label> unavailable"), and with S3RE_SCREEN_DUMP=<dir> writes
// <dir>\<label>.bmp. Call it on the menu thread (between frames).
void LogMenuScreen(const game::menus::CDrawThread* thread, const char* label);

// The same for what the in-game drawer (g_drawer) drew last. Call it on the
// logic thread when the draw thread has nothing to draw (input_script.cpp).
void LogGameScreen(const char* label);

}  // namespace s3re::tooling

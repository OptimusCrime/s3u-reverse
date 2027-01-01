// The start of a menu video. Its end is StopVideo (drawer_stop_video.cpp).

#include "game/debug_log.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "registration.h"
#include "system/media.h"
#include "system/windowing.h"

#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kKeepGraphics = 1;
constexpr std::uint32_t kMessageVideoStarts = 0x804;  // to the window thread
constexpr std::int32_t kHiddenCursor = -1;

}  // namespace

// Plays a video in the menus (the intro, the campaign videos): releases the drawer's surfaces, hides the cursor and
// starts the film; the window is notified when it ends (then StopVideo runs). 0, or the player's error.
std::uint32_t menus::CDrawer::PlayVideo(const std::string& file) {
    ReleaseSurfaces(kKeepGraphics);
    SendToWindow(window, kMessageVideoStarts, 0, 0);
    SetCursor(kHiddenCursor);
    const std::uint32_t result = PlayFilm(file, window);
    DebugLog(texts::kMciResultLog, result, file.c_str());
    return result;
}

S3RE_METHOD(0x004988d0, menus::CDrawer::PlayVideo);

}  // namespace s3re::game

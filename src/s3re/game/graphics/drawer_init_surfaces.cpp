#include "game/framework/win32_throwers.h"
#include "game/framework/surface_access.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "system/drawing.h"
#include "system/program.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {
struct CDrawer;
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::int32_t kTransparent = 1;      // TRANSPARENT
constexpr std::uint32_t kWordBreak = 0x10;    // DT_WORDBREAK
constexpr std::uint32_t kLineSetBkMode = 28;  // DrawInitSurfaces.cpp

}  // namespace

S3RE_METHOD(0x0042dbb0, CDrawer::ShowTextScreen);

// Shows a full-screen text (probably the start-up and network status messages) on a surface through GDI and flips it to
// the screen.
void CDrawer::ShowTextScreen(framework::CSurface* surface, const std::string& text) {
    PixelRect rect{0, 0, g_displayWidth, g_displayHeight};
    ddraw::DeviceContext dc = nullptr;
    ddraw::GetDCChecked(surface, &dc);
    if (SetPaperMode(dc, kTransparent) == 0) {
        std::string message;
        const std::uint32_t error = LastSystemError();
        Win32_ThrowWin32Error(texts::kSetBkModeTransparent, texts::kDrawInitSurfacesFile, kLineSetBkMode, error,
                              &message);
    }
    DrawTextInside(dc, text.c_str(), -1, &rect, kWordBreak);
    ddraw::ReleaseDCChecked(surface, dc);
    DoFlip();
}

}  // namespace s3re::game

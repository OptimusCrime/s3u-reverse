// Changing the display mode of the in-game drawer.

#include "game/graphics/direct_draw.h"
#include "game/graphics/draw_data_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/directx_draw.h"
#include "game/framework/directx_drawer.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "game/texts.h"
#include "game/thread_order.h"
#include "msvc6/virtual_class.h"
#include "registration.h"
#include "system/windowing.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kMessageSetDisplayMode = 0x804;  // to the game window: wParam = mode index
constexpr std::uint32_t kBitsPerPixel = 16;
constexpr std::int32_t kAnyMode = 250;         // options +0xa0: passes the check
constexpr std::uint32_t kRedoFirstStep = 250;  // g_logicStartState

using ddraw::SurfaceDesc;

// The layout globals per display mode as ChangeDisplayMode writes them.
struct ModeLayout {
    std::int32_t mode, width, height, viewWidth, viewHeight, layout20, sidebarWidth;
    std::int32_t minimapWidth, minimapLeft, minimapTop, minimapBottom, cellSize, originX, originY;
};

constexpr ModeLayout kModeLayouts[] = {
    {1, 640, 480, 504, 480, 437, 136, 128, 4, 10, 142, 3, 8, 152},  // minimapLeft 4 (SetScreenLayout: 5)
    {2, 800, 600, 624, 600, 540, 176, 160, 8, 5, 170, 4, 8, 171},
    {3, 1024, 768, 808, 768, 697, 216, 208, 6, 8, 224, 5, 8, 228},
};

std::uint32_t ModeIndex(std::uint32_t width) {
    if (width == 1024) {
        return 2;
    }
    return width == 800 ? 1 : 0;
}

void ApplyModeLayout(const ModeLayout& layout) {
    g_displayMode = layout.mode;
    g_displayWidth = layout.width;
    g_displayHeight = layout.height;
    g_displayBitsPerPixel = static_cast<std::int32_t>(kBitsPerPixel);
    g_screenWidth = static_cast<std::uint32_t>(layout.viewWidth);
    g_screenHeight = static_cast<std::uint32_t>(layout.viewHeight);
    g_layout730f20 = layout.layout20;
    g_sidebarWidth = layout.sidebarWidth;
    g_layout7dfd58 = 0;
    g_minimapWidth = layout.minimapWidth;
    g_minimapLeft = layout.minimapLeft;
    g_minimapTop = layout.minimapTop;
    g_minimapBottom = layout.minimapBottom;
    g_uiCellSize = layout.cellSize;
    g_drawOriginX = static_cast<std::uint32_t>(layout.originX);
    g_drawOriginY = static_cast<std::uint32_t>(layout.originY);
}

}  // namespace

// Switches the screen to another resolution (unless it is already set), recreating the drawing surfaces around the
// switch.
std::uint32_t CDrawer::SetDisplayMode(std::uint32_t width, std::uint32_t height, std::uint32_t bpp,
                                      std::uint32_t refresh, std::uint32_t) {
    const std::uint32_t index = ModeIndex(width);
    const bool hadSurfaces = surfacesMade != 0;
    if (hadSurfaces) {
        ReleaseSurfaces(1);
    }
    SurfaceDesc current;
    DDGetDisplayMode(&current);
    DebugLog(texts::kOldDisplayMode, current.width, current.height, current.pixel_format.bit_count);
    std::uint32_t result;
    if (current.width == width && current.height == height && current.pixel_format.bit_count == bpp &&
        (refresh == 0 || current.refresh_rate == refresh)) {
        DebugLog(texts::kSkippingSetDisplayMode);
        result = refresh;
    } else {
        result = static_cast<std::uint32_t>(SendToWindow(window, kMessageSetDisplayMode, index, 0));
    }
    if (hadSurfaces) {
        result = CreateSurfaces(1);
        if (g_drawThread.get() != nullptr) {
            result = g_drawThread.get()->RequestFullRedraw();
        }
    }
    return result;
}

// Applies the display resolution chosen in the in-game options: sets the screen layout for it and switches the display
// mode.
std::uint32_t CDrawer::ChangeDisplayMode(const DrawDataView* data) {
    const std::int32_t chosen = static_cast<std::int32_t>(data->logic_start_state);
    const bool known = (chosen >= 1 && chosen <= 3) || chosen == kAnyMode;  // (1..3 compared unsigned)
    if (!known && g_fastForwarding == 0) {
        return 0;
    }
    for (const ModeLayout& layout : kModeLayouts) {
        if (static_cast<std::int32_t>(data->logic_start_state) == layout.mode && g_displayMode != layout.mode) {
            ApplyModeLayout(layout);
            SetDisplayMode(static_cast<std::uint32_t>(layout.width), static_cast<std::uint32_t>(layout.height),
                           kBitsPerPixel, 0, 0);
            Publish(g_logicStartState, kRedoFirstStep);  // (the logic thread then reads the layout)
        }
    }
    return 1;
}

S3RE_METHOD(0x0042ce90, CDrawer::SetDisplayMode);
S3RE_METHOD(0x004c7490, CDrawer::ChangeDisplayMode);

}  // namespace s3re::game

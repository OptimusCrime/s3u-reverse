// The part of the landscape surface that the screen shows, as up to four rectangles: the surface wraps around in both
// directions, and 40 rows at its bottom are left out. Each horizontal wrap also moves the rows one down, as in the
// original.

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr int kLeftMargin = 8;   // the surface is drawn from 8 pixels right of the scroll position
constexpr int kTopMargin = 31;   // ... and 31 pixels down
constexpr int kBottomBand = 40;  // pixels at the bottom of the surface never shown
constexpr std::size_t kMaxRects = 4;

}  // namespace

S3RE_METHOD(0x0054c9d0, framework::CLandscapeSurface::BlitVisibleArea);

// Copies the visible part of the landscape (the scrolled map view) onto the screen, splitting it where the surface
// wraps around.
void framework::CLandscapeSurface::BlitVisibleArea() {
    const auto surfaceWidth = static_cast<int>(width);
    const auto surfaceHeight = static_cast<int>(height);
    const int shownHeight = surfaceHeight - kBottomBand;
    int top = scroll_y + kTopMargin;
    while (top >= shownHeight) {
        top += kBottomBand - surfaceHeight;
    }
    int bottom = g_screenHeight + top;
    if (bottom > shownHeight) {
        bottom = surfaceHeight - kBottomBand;
    }
    int left = scroll_x + kLeftMargin;
    int wraps = 0;
    while (left >= surfaceWidth) {  // each wrap also moves the rows down (as the original)
        left -= surfaceWidth;
        ++top;
        ++bottom;
        ++wraps;
    }
    int right = g_screenWidth + left;
    if (right > surfaceWidth) {
        right = surfaceWidth;
    }
    const auto sidebar = static_cast<int>(g_sidebarWidth.get());
    const auto originY = static_cast<int>(g_layout7dfd58.get());
    const int width = right - left;
    const int height = bottom - top;

    PixelRect source[kMaxRects] = {};
    PixelRect destination[kMaxRects] = {};
    source[0] = {left, top, right, bottom};
    destination[0] = {sidebar, originY, sidebar + width, originY + height};
    int count = 1;
    if (height != g_screenHeight) {
        const int rest = g_screenHeight - height;
        source[1] = {left, wraps, right, rest + wraps};
        destination[1] = {sidebar, originY + height, sidebar + width, g_screenHeight + originY};
        count = 2;
    }
    if (width != g_screenWidth) {
        const int strip = g_screenWidth - width;
        const int stripLeft = width + sidebar;
        const int stripRight = sidebar + g_screenWidth;
        source[count] = {0, top + 1, strip, bottom + 1};
        destination[count] = {stripLeft, originY, stripRight, originY + height};
        ++count;
        if (height != g_screenHeight) {
            const int rest = g_screenHeight - height;
            source[count] = {0, wraps + 1, strip, rest + wraps + 1};
            destination[count] = {stripLeft, height + originY, stripRight, originY + g_screenHeight};
            ++count;
        }
    }
    blit(this, target, count, source, destination);
}

}  // namespace s3re::game

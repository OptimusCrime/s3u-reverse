// The part of the landscape surface that the screen shows, as up to four rectangles: the surface wraps around in both
// directions, and 40 rows at its bottom are left out. Each horizontal wrap also moves the rows one down, as in the
// original.

#include "game/graphics/landscape_blit.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kLeftMargin = 8;   // the surface is drawn from 8 pixels right of the scroll position
constexpr std::uint32_t kTopMargin = 31;   // ... and 31 pixels down
constexpr std::uint32_t kBottomBand = 40;  // pixels at the bottom of the surface never shown
constexpr std::size_t kMaxRects = 4;

// A RECT from the unsigned pixel positions of the computation below.
PixelRect Rect(std::uint32_t left, std::uint32_t top, std::uint32_t right, std::uint32_t bottom) {
    return {static_cast<std::int32_t>(left), static_cast<std::int32_t>(top), static_cast<std::int32_t>(right),
            static_cast<std::int32_t>(bottom)};
}

}  // namespace

void CLandscapeSurface_BlitVisibleArea(framework::CLandscapeSurface* self);

S3RE_FUNCTION(0x0054c9d0, CLandscapeSurface_BlitVisibleArea);

// Copies the visible part of the landscape (the scrolled map view) onto the screen, splitting it where the surface
// wraps around.
void CLandscapeSurface_BlitVisibleArea(framework::CLandscapeSurface* self) {
    const auto surfaceWidth = static_cast<std::uint32_t>(self->width);
    const auto surfaceHeight = static_cast<std::uint32_t>(self->height);
    const std::uint32_t shownHeight = surfaceHeight - kBottomBand;
    std::uint32_t top = self->scroll_y + kTopMargin;
    while (top >= shownHeight) {
        top += kBottomBand - surfaceHeight;
    }
    std::uint32_t bottom = g_screenHeight + top;
    if (bottom > shownHeight) {
        bottom = surfaceHeight - kBottomBand;
    }
    std::uint32_t left = self->scroll_x + kLeftMargin;
    std::uint32_t wraps = 0;
    while (left >= surfaceWidth) {  // each wrap also moves the rows down (as the original)
        left -= surfaceWidth;
        ++top;
        ++bottom;
        ++wraps;
    }
    std::uint32_t right = g_screenWidth + left;
    if (right > surfaceWidth) {
        right = surfaceWidth;
    }
    const auto sidebar = static_cast<std::uint32_t>(g_sidebarWidth.get());
    const auto originY = static_cast<std::uint32_t>(g_layout7dfd58.get());
    const std::uint32_t width = right - left;
    const std::uint32_t height = bottom - top;

    PixelRect source[kMaxRects] = {};
    PixelRect destination[kMaxRects] = {};
    source[0] = Rect(left, top, right, bottom);
    destination[0] = Rect(sidebar, originY, sidebar + width, originY + height);
    std::uint32_t count = 1;
    if (height != g_screenHeight) {
        const std::uint32_t rest = g_screenHeight - height;
        source[1] = Rect(left, wraps, right, rest + wraps);
        destination[1] = Rect(sidebar, originY + height, sidebar + width, g_screenHeight + originY);
        count = 2;
    }
    if (width != g_screenWidth) {
        const std::uint32_t strip = g_screenWidth - width;
        const std::uint32_t stripLeft = width + sidebar;
        const std::uint32_t stripRight = sidebar + g_screenWidth;
        source[count] = Rect(0, top + 1, strip, bottom + 1);
        destination[count] = Rect(stripLeft, originY, stripRight, originY + height);
        ++count;
        if (height != g_screenHeight) {
            const std::uint32_t rest = g_screenHeight - height;
            source[count] = Rect(0, wraps + 1, strip, rest + wraps + 1);
            destination[count] = Rect(stripLeft, height + originY, stripRight, originY + g_screenHeight);
            ++count;
        }
    }
    self->blit(self, self->target, count, source, destination);
}

}  // namespace s3re::game

// CLandscapeSurface::BlitVisibleArea (0x0054c9d0, Volker\landscape.cpp):
// the part of the landscape surface that the screen shows, as up to four
// rectangles (the surface wraps around in both directions), handed to the
// surface's blit function.
//
// thiscall (), no arguments. The surface (fields below; the C++ layout of
// the whole object is framework_layout.h's CLandscapeSurface) is drawn
// 8 pixels right and 31 down of its scroll position (+0x68, +0x6c), with
// a 40-pixel band at the bottom left out: the source top is taken modulo
// height - 40 (by repeated adding of 40 - height while it is at least
// height - 40), the bottom is top + g_screenHeight, clamped to height - 40;
// the left is taken modulo the width by repeated subtraction, and every
// subtraction also moves the top and bottom one row down (a quirk; kept),
// the right is left + g_screenWidth, clamped to the width. The first
// rectangle goes to (g_sidebarWidth, g_layout7dfd58). If its height isn't
// the screen height, a second one below it: source rows from the number
// of horizontal wraps (as the original computes them) for the rest of the
// screen height. If its width isn't the screen width, the strip(s) to the
// right from source column 0 (rows top + 1 .. bottom + 1, and for the
// lower one the wraps + 1 .. rest + wraps + 1). All compares are unsigned.
// Then blit(ECX = this, EDX = +0x70, count, source rects, destination
// rects) through the function pointer +0x84 (it pops its arguments). EAX =
// what it returns. Rects are (left, top, right, bottom).

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kLeftMargin = 8;     // the surface is drawn from 8 pixels right of the scroll position
constexpr std::uint32_t kTopMargin = 31;     // ... and 31 pixels down
constexpr std::uint32_t kBottomBand = 40;    // pixels at the bottom of the surface never shown
constexpr std::size_t kMaxRects = 4;

// A RECT from the unsigned pixel positions of the computation below.
PixelRect Rect(std::uint32_t left, std::uint32_t top, std::uint32_t right, std::uint32_t bottom) {
    return {static_cast<std::int32_t>(left), static_cast<std::int32_t>(top), static_cast<std::int32_t>(right), static_cast<std::int32_t>(bottom)};
}

}  // namespace

void __fastcall CLandscapeSurface_BlitVisibleArea(framework::CLandscapeSurface* self, void* edx);
using BlitVisibleAreaFn = decltype(&CLandscapeSurface_BlitVisibleArea);

S3RE_HOOK(0x0054c9d0, CLandscapeSurface_BlitVisibleArea, decltype(&CLandscapeSurface_BlitVisibleArea),
          Original_CLandscapeSurface_BlitVisibleArea, CLandscapeSurface_BlitVisibleArea);

// Purpose: copies the visible part of the landscape (the scrolled map
// view) onto the screen, splitting it where the surface wraps around.
void __fastcall CLandscapeSurface_BlitVisibleArea(framework::CLandscapeSurface* self, void* /*edx*/) {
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

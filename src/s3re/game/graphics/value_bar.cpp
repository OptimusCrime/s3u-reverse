#include "game/graphics/graphics_helpers.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "registration.h"

#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kDarkShade = 180;   // 0xb4
constexpr std::uint32_t kLightShade = 220;  // 0xdc
constexpr std::uint32_t kWhite = 255;
constexpr int kGradientStart = 40;   // 0x28
constexpr int kGradientRange = 180;  // 0xb4 added per column, divided by the width

void DrawColumn(CDrawer* target, int x, int top, int bottom, std::uint32_t colour) {
    for (int y = top; y <= bottom; ++y) {
        target->PutPixel(x, y, colour);
    }
}

}  // namespace

S3RE_METHOD(0x004d79c0, CDrawer::DrawValueBar);

// Draws a framed bar for a value against a limit: a gradient filled in proportion when the value is above the limit,
// otherwise stripes (probably one bar of a statistics screen).
void CDrawer::DrawValueBar(int left, int top, int right, int bottom, std::uint32_t value, std::uint32_t limit) {
    const std::uint32_t dark = Render_PackColour(0, kDarkShade, kDarkShade);
    const std::uint32_t light = Render_PackColour(0, kLightShade, kLightShade);
    const std::uint32_t white = Render_PackColour(kWhite, kWhite, kWhite);

    // The frame.
    for (int x = left; x <= right; ++x) {
        PutPixel(x, top, white);
        PutPixel(x, bottom, white);
    }
    for (int y = top; y <= bottom; ++y) {
        PutPixel(left, y, white);
        PutPixel(right, y, white);
    }

    const int innerLeft = left + 1;
    const int innerTop = top + 1;
    const int innerBottom = bottom - 1;
    const int width = right - innerLeft;

    if (value > limit) {
        // The gradient.
        const int last = (width - 1) * limit / value;
        int shade = 0;
        for (int i = 0; i <= last; ++i, shade += kGradientRange) {
            const int c = shade / width + kGradientStart;
            DrawColumn(this, innerLeft + i, innerTop, innerBottom, Render_PackColour(0, c, c));
        }
        return;
    }

    // The stripes.
    const std::uint32_t advance = (limit << 16) / width;
    std::uint32_t colour = light;
    std::uint32_t position = 0;
    std::uint32_t mark = value;  // (a value of 0 gives steps that wrap, as in the original)
    std::uint32_t step = value;
    for (int i = 0; i < width; ++i) {
        position += advance;
        if (position >= mark << 16) {
            step = step + (step - 1) / 4 + 1;
            mark += step;
            colour = static_cast<std::uint16_t>(colour) == static_cast<std::uint16_t>(dark) ? light : dark;
        }
        DrawColumn(this, innerLeft + i, innerTop, innerBottom, colour);
    }
}

}  // namespace s3re::game

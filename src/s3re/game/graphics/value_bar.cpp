#include "game/graphics/graphics_helpers.h"
#include "game/graphics/value_bar.h"
#include "game/call.h"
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
constexpr std::uint32_t kGradientStart = 40;   // 0x28
constexpr std::uint32_t kGradientRange = 180;  // 0xb4 added per column, divided by the width

std::uint32_t PackColour(std::uint32_t c1, std::uint32_t c2, std::uint32_t c3) { return Render_PackColour(c1, c2, c3); }

void PutPixel(CDrawer* target, std::uint32_t x, std::uint32_t y, std::uint32_t colour) {
    Render_PutPixel16(target, x, y, colour);
}

void DrawColumn(CDrawer* target, std::uint32_t x, std::uint32_t top, std::uint32_t bottom, std::uint32_t colour) {
    for (std::uint32_t y = top; y <= bottom; ++y) {
        PutPixel(target, x, y, colour);
    }
}

}  // namespace

void Render_DrawValueBar(CDrawer* target, std::uint32_t left, std::uint32_t top, std::uint32_t right,
                         std::uint32_t bottom, std::uint32_t value, std::uint32_t limit);

S3RE_FUNCTION(0x004d79c0, Render_DrawValueBar);

// Draws a framed bar for a value against a limit: a gradient filled in proportion when the value is above the limit,
// otherwise stripes (probably one bar of a statistics screen).
void Render_DrawValueBar(CDrawer* target, std::uint32_t left, std::uint32_t top, std::uint32_t right,
                         std::uint32_t bottom, std::uint32_t value, std::uint32_t limit) {
    const std::uint32_t dark = PackColour(0, kDarkShade, kDarkShade);
    const std::uint32_t light = PackColour(0, kLightShade, kLightShade);
    const std::uint32_t white = PackColour(kWhite, kWhite, kWhite);

    // The frame (0x4d7a1d..0x4d7a67).
    for (std::uint32_t x = left; x <= right; ++x) {
        PutPixel(target, x, top, white);
        PutPixel(target, x, bottom, white);
    }
    for (std::uint32_t y = top; y <= bottom; ++y) {
        PutPixel(target, left, y, white);
        PutPixel(target, right, y, white);
    }

    const std::uint32_t innerLeft = left + 1;
    const std::uint32_t innerTop = top + 1;
    const std::uint32_t innerBottom = bottom - 1;
    const std::uint32_t width = right - innerLeft;

    if (value > limit) {
        // The gradient (0x4d7a96..0x4d7b14).
        const std::uint32_t last = (width - 1) * limit / value;
        std::uint32_t shade = 0;
        for (std::uint32_t i = 0; i <= last; ++i, shade += kGradientRange) {
            const std::uint32_t c = shade / width + kGradientStart;
            DrawColumn(target, innerLeft + i, innerTop, innerBottom, PackColour(0, c, c));
        }
        return;
    }

    // The stripes (0x4d7b20..0x4d7bc3).
    const std::uint32_t advance = (limit << 16) / width;
    std::uint32_t colour = light;
    std::uint32_t position = 0;
    std::uint32_t mark = value;
    std::uint32_t step = value;
    for (std::uint32_t i = 0; i < width; ++i) {
        position += advance;
        if (position >= mark << 16) {
            step = step + (step - 1) / 4 + 1;
            mark += step;
            colour = static_cast<std::uint16_t>(colour) == static_cast<std::uint16_t>(dark) ? light : dark;
        }
        DrawColumn(target, innerLeft + i, innerTop, innerBottom, colour);
    }
}

}  // namespace s3re::game

// Render::DrawValueBar (0x004d79c0, was Logic_sub_4d79c0): (left, top,
// right, bottom, value, limit) thiscall on the drawing object of
// Render::PutPixel16, ret 0x18; EAX not used. Its only caller is the big
// draw function 0x4b4d00 (0x4c1f6e), which draws eight such bars side by
// side from a table of values (probably a statistics screen).
//
// All coordinates and values are unsigned. It draws:
//  - a white frame (PackColour(255, 255, 255)): the rows `top` and `bottom`
//    from `left` to `right`, then the columns `left` and `right` from `top`
//    to `bottom`, pixel by pixel (Render::PutPixel16 0x4c7ac0);
//  - inside it (columns from left + 1, rows top + 1 .. bottom - 1; width =
//    right - left - 1):
//    - value > limit: a gradient of (width - 1) * limit / value + 1 columns
//      (the product wraps at 32 bits), column i in PackColour(0, c, c) with
//      c = 40 + i * 180 / width;
//    - value <= limit: all `width` columns striped in two cyan shades
//      (PackColour(0, 180, 180) and (0, 220, 220), starting with the
//      lighter one): a 16.16 position advances by (limit << 16) / width per
//      column, and each time it passes mark << 16 (mark starts at `value`)
//      the shade changes and the mark moves on by a step that starts at
//      `value` and grows to step + (step - 1) / 4 + 1 each time. The shade
//      test compares only the low 16 bits of the current colour with the
//      darker shade.
// A width of 0 divides by zero (an integer division fault), as in the
// original. The pixel colours come from Render::PackColour 0x4c7b00 (the
// colours are packed once, in the original's order: dark, light, white).

#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "hooks.h"

#include <cstdint>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __stdcall Render_PackColour(std::uint32_t c1, std::uint32_t c2, std::uint32_t c3);  // graphics/graphics_helpers.cpp
std::uint32_t __fastcall Render_PutPixel16(CDrawer* self, void*, std::uint32_t x, std::uint32_t y, std::uint32_t colour);  // graphics/graphics_helpers.cpp

namespace {

constexpr std::uintptr_t kPackColour = 0x004c7b00;  // Render::PackColour (verified)
constexpr std::uintptr_t kPutPixel = 0x004c7ac0;    // Render::PutPixel16 (verified)

constexpr std::uint32_t kDarkShade = 180;     // 0xb4
constexpr std::uint32_t kLightShade = 220;    // 0xdc
constexpr std::uint32_t kWhite = 255;
constexpr std::uint32_t kGradientStart = 40;  // 0x28
constexpr std::uint32_t kGradientRange = 180;  // 0xb4 added per column, divided by the width

std::uint32_t PackColour(std::uint32_t c1, std::uint32_t c2, std::uint32_t c3) {
    return S3RE_CALL(kPackColour, Render_PackColour)(c1, c2, c3);
}

void PutPixel(CDrawer* target, std::uint32_t x, std::uint32_t y, std::uint32_t colour) {
    S3RE_CALL(kPutPixel, Render_PutPixel16)(target, nullptr, x, y, colour);
}

void DrawColumn(CDrawer* target, std::uint32_t x, std::uint32_t top, std::uint32_t bottom, std::uint32_t colour) {
    for (std::uint32_t y = top; y <= bottom; ++y) {
        PutPixel(target, x, y, colour);
    }
}

}  // namespace

void __fastcall Render_DrawValueBar(CDrawer* target, void* edx, std::uint32_t left, std::uint32_t top,
                                    std::uint32_t right, std::uint32_t bottom, std::uint32_t value,
                                    std::uint32_t limit);

using DrawValueBarFn = decltype(&Render_DrawValueBar);
S3RE_HOOK(0x004d79c0, Render_DrawValueBar, DrawValueBarFn, Original_Render_DrawValueBar, Render_DrawValueBar);

// Purpose: Draws a framed bar for a value against a limit: a gradient filled
// in proportion when the value is above the limit, otherwise stripes
// (probably one bar of a statistics screen).
void __fastcall Render_DrawValueBar(CDrawer* target, void* /*edx*/, std::uint32_t left, std::uint32_t top,
                                    std::uint32_t right, std::uint32_t bottom, std::uint32_t value,
                                    std::uint32_t limit) {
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

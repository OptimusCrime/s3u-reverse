#pragma once

// The span functions: one run of a sprite's or shadow's pixels, drawn into a
// 16-bit surface (gfx_spans.cpp). The blitters (gfx_rle.cpp, gfx_draw.cpp)
// call them through g_shadeSpan, g_maskedSpan and g_shadowSpan.span.
//
// `dst` is the next pixel to draw and `rle` the next byte of the image's
// run-length data (its 16-bit pixels lie at even addresses); both move on.

#include <cstdint>

namespace s3re::game {

// Draws pixels in pairs up to `dstEnd`, then one more if `odd` isn't 0.
using ShadeSpanFn = void(__fastcall*)(std::uint16_t** dst, std::uint16_t* dstEnd, const std::uint8_t** rle,
                                      std::uint32_t odd);
// Draws the pixels whose byte in the dither row `mask` isn't 0.
using MaskedSpanFn = void(__fastcall*)(std::uint16_t** dst, std::uint16_t* dstEnd, const std::uint8_t** rle,
                                       const std::uint8_t* mask, std::uint32_t* maskIndex);
// Darkens the surface's pixels; `phase` counts them for the checkerboard.
using ShadowSpanFn = void(__fastcall*)(std::uint16_t** dst, std::uint16_t* dstEnd, std::uint32_t* phase,
                                       std::uint32_t parity);

}  // namespace s3re::game

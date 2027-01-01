#pragma once

// What gfx_rle.cpp offers the other files.

#include "game/class_types.h"
#include "game/graphics/gfx_layout.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// A packed point: x in the low word, y in the high one.
inline std::int16_t PointX(std::uint32_t point) { return static_cast<std::int16_t>(point & 0xffff); }
inline std::int16_t PointY(std::uint32_t point) { return static_cast<std::int16_t>(point >> 16); }

// The first pixel of a sprite at a packed point.
inline std::uint16_t* SpriteRowStart(const gfx::SurfaceDesc& desc, std::uint32_t pos) {
    // (signed: a sprite may start above or to the left of the surface)
    const std::ptrdiff_t row = (desc.pitch * PointY(pos)) >> 1;
    return static_cast<std::uint16_t*>(desc.surface) + (row + PointX(pos));
}

// Pixels from one row to the next.
inline std::uint32_t RowStep(const gfx::SurfaceDesc& desc) { return static_cast<std::uint32_t>(desc.pitch) >> 1; }

void ColorIndexedVerticalClip(std::int32_t* skipTop, std::int32_t* rows, std::uint32_t pos, std::uint32_t size,
                              std::int32_t, std::int32_t top, std::int32_t, std::int32_t bottom);
void ColorIndexedSkipRows(const gfx::SurfaceDesc* desc, std::int32_t rows, const std::uint8_t** rle,
                          std::uint16_t** dst);
void ShadowVerticalClip(std::int32_t* skipTop, std::int32_t* rows, std::uint32_t pos, std::uint32_t size, std::int32_t,
                        std::int32_t top, std::int32_t, std::int32_t bottom);
void ShadowSkipRows(const gfx::SurfaceDesc* desc, std::int32_t rowsA, std::int32_t rowsB, const std::uint8_t** rle,
                    std::uint16_t** dst);
void BlitRle16_ClipLeft(std::int32_t visible, std::int32_t hidden, gfx::SurfaceDesc desc, std::uint32_t pos,
                        std::uint32_t size, const std::uint8_t* rle, gfx::ClipRect clip);
void BlitRle16_ClipBoth(std::int32_t visible, std::int32_t hidden, gfx::SurfaceDesc desc, std::uint32_t pos,
                        std::uint32_t size, const std::uint8_t* rle, gfx::ClipRect clip);
void BlitRle16_ClipRight(std::int32_t visible, std::int32_t hidden, gfx::SurfaceDesc desc, std::uint32_t pos,
                         std::uint32_t size, const std::uint8_t* rle, gfx::ClipRect clip);
void BlitRle16_Shaded(std::int32_t visible, std::int32_t hidden, gfx::SurfaceDesc desc, std::uint32_t pos,
                      std::uint32_t size, const std::uint8_t* rle, gfx::ClipRect clip);
void BlitRle16_FullBright(std::int32_t visible, std::int32_t hidden, gfx::SurfaceDesc desc, std::uint32_t pos,
                          std::uint32_t size, const std::uint8_t* rle, gfx::ClipRect clip);

}  // namespace s3re::game

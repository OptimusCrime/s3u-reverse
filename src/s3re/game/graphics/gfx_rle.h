#pragma once

// What gfx_rle.cpp offers the other files.

#include "game/class_types.h"
#include "game/graphics/gfx_layout.h"

#include <cstdint>

namespace s3re::game {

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

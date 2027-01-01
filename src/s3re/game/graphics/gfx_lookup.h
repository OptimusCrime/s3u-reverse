#pragma once

// The records of the graphics files an image reference refers to.

#include "game/file_view.h"
#include "game/graphics/gfx_layout.h"
#include "game/graphics/gfx_records.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::gfx {

// A list of images (what an animation id names): the frame count, then per
// frame the offset of its image from the list's start.
struct ImageList {
    std::uint8_t unk00[7];     // dword 0x1402, word 8, byte 0
    std::uint8_t count;        // +0x07
    std::uint32_t offsets[1];  // +0x08 variable length
};
static_assert(offsetof(ImageList, count) == 7);
static_assert(offsetof(ImageList, offsets) == 8);

// The start of a sprite's image.
struct SpriteStart {
    std::uint16_t header_bytes[2];  // +0x00 a dword, 12 (at an even place only)
    std::uint16_t width;            // +0x04
    std::uint16_t height;           // +0x06
    Point16 offset;                 // +0x08 added to the position it is drawn at
};
static_assert(offsetof(SpriteStart, offset) == 8);

// The record an image reference refers to.
template <typename T>
const T* RecordOf(GfxDword image) {
    return AtFileOffset<T>(image.image, 0);
}

// One image of a list, image 0 when the index is out of range (ListImageChecked does the same for an unsigned one).
inline GfxDword FrameOf(GfxDword list, std::int32_t frame) {
    const ImageList* const images = RecordOf<ImageList>(list);
    const std::uint32_t offset = frame >= 0 && frame < images->count ? images->offsets[frame] : images->offsets[0];
    return {list.image + offset};
}

inline Point16 MakePoint(std::uint32_t x, std::uint32_t y) {
    return {static_cast<std::uint16_t>(x), static_cast<std::uint16_t>(y)};
}

}  // namespace s3re::game::gfx

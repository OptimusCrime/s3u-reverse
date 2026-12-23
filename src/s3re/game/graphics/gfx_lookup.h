#pragma once

// Looking up images in the graphics files, with the result by value. The
// original's functions write it through an out pointer and return that.

#include "game/file_view.h"
#include "game/graphics/gfx_layout.h"
#include "game/graphics/gfx_records.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::gfx {

// The image list of an animation: the sprites, their player-colour layer,
// their shadows.
inline GfxDword Animation(CGraphicsData* graphics, std::uint32_t id) {
    GfxDword slot{};
    return *graphics->AnimationPointer(&slot, id);
}
inline GfxDword ColourAnimation(CGraphicsData* graphics, std::uint32_t id) {
    GfxDword slot{};
    return *graphics->ColorIndexedAnimationPointer(&slot, id);
}
inline GfxDword ShadowAnimation(CGraphicsData* graphics, std::uint32_t id) {
    GfxDword slot{};
    return *graphics->ShadowAnimationPointer(&slot, id);
}
inline GfxDword GuiImage(CGraphicsData* graphics, std::uint32_t id) {
    GfxDword slot{};
    return *graphics->GuiImagePointer(&slot, id);
}

// One image of a list. Checked: image 0 when the index is out of range.
inline GfxDword ListImage(GfxDword list, std::uint32_t index) {
    GfxDword slot{};
    return *list.ListImage(&slot, index);
}
inline GfxDword ListImageChecked(GfxDword list, std::uint32_t index) {
    GfxDword slot{};
    return *list.ListImageChecked(&slot, index);
}
// The same through DrawBuilding.cpp's own copy of the function.
inline GfxDword ListImageChecked_4b19c0(GfxDword list, std::uint32_t index) {
    GfxDword slot{};
    return *list.ListImageChecked_4b19c0(&slot, index);
}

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
    std::uint8_t unk00[8];
    Point16 offset;  // +0x08 added to the position it is drawn at
};
static_assert(offsetof(SpriteStart, offset) == 8);

// The record an image reference refers to.
template <typename T>
const T* RecordOf(GfxDword image) {
    return AtFileOffset<T>(image.image, 0);
}

// One image of a list, image 0 when the index is out of range (inlined in
// the original's drawing code; elsewhere it calls ListImageChecked).
inline GfxDword FrameOf(GfxDword list, std::int32_t frame) {
    const ImageList* const images = RecordOf<ImageList>(list);
    const std::uint32_t offset =
        frame >= 0 && frame < images->count ? images->offsets[frame] : images->offsets[0];
    return {list.image + offset};
}

inline Point16 MakePoint(std::uint32_t x, std::uint32_t y) {
    Point16 point;
    return *point.Construct(x, y);
}

}  // namespace s3re::game::gfx

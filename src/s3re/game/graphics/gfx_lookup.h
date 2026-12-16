#pragma once

// Looking up images in the graphics files, with the result by value. The
// original's functions write it through an out pointer and return that.

#include "game/graphics/gfx_layout.h"
#include "game/graphics/gfx_records.h"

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

inline Point16 MakePoint(std::uint32_t x, std::uint32_t y) {
    Point16 point;
    return *point.Construct(x, y);
}

}  // namespace s3re::game::gfx

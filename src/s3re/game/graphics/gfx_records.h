#pragma once

// The small value objects of the graphics data.

#include <cstddef>
#include <cstdint>

namespace s3re::game::gfx {

#pragma pack(push, 1)

// One reference to an image or image list (the GfxDword object).
struct GfxDword {
    std::uint32_t image;  // +0x00 address in a mapped GFX file
};

// A resolved sequence frame.
struct SequenceFrame {
    std::int16_t offsetX;           // +0x00
    std::int16_t offsetY;           // +0x02
    std::uint32_t body;             // +0x04 image address
    std::uint32_t colorIndexed;     // +0x08
    std::uint32_t shadow;           // +0x0c
    std::uint32_t sound;            // +0x10
};
static_assert(sizeof(SequenceFrame) == 0x14);

// Two 16-bit values: a point or a size.
struct Point16 {
    std::uint16_t x;  // +0x00
    std::uint16_t y;  // +0x02
};

#pragma pack(pop)

}  // namespace s3re::game::gfx

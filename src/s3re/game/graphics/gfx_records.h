#pragma once

// The small value objects of the graphics data.

#include "game/class_types.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::gfx {

// A clip rectangle (left/top inclusive, right/bottom exclusive): the one of
// the menus' controls, which hand theirs to the drawing code as they are.
using ClipRect = PixelRect;

// One reference to an image or image list (the GfxDword object).
struct GfxDword {
    const std::uint8_t* image;  // +0x00 its first byte in a mapped GFX file (null: none)

    GfxDword* Construct(const std::uint8_t* value);
    void DrawColorIndexed(const ddraw::SurfaceDesc* desc, const Point16* pos, const ClipRect* clip,
                          const std::uint16_t* palette);
    void DrawGuiImage(const ddraw::SurfaceDesc* desc, Point16 pos, ClipRect clip, std::uint32_t brightness);
    void DrawShadow(const ddraw::SurfaceDesc* desc, const Point16* pos, const ClipRect* clip, std::int32_t shift,
                    std::uint32_t fraction);
    void DrawSprite(const ddraw::SurfaceDesc* desc, const Point16* pos, const ClipRect* clip,
                    std::uint32_t brightness, std::uint32_t fraction);
    const std::uint8_t* GuiExtraBytes();
    std::uint32_t GuiExtraCount();
    const std::uint8_t* GuiRleData();
    std::uint32_t IsValid();
    GfxDword* ListImage(GfxDword* out, std::uint32_t index);
    GfxDword* ListImageChecked(GfxDword* out, std::uint32_t index);
    GfxDword* ListImageChecked_4b19c0(GfxDword* out, std::uint32_t index);
    Point16* PointAt0(Point16* out);
    Point16* PointAt4(Point16* out);
    const std::uint8_t* SpriteExtraBytes();
    std::uint32_t SpriteExtraCount();
    const std::uint8_t* SpriteRleData();
    const std::uint8_t* SpriteRleData16();
    std::uint32_t TextureExtraByte(std::uint32_t index);
    const std::uint8_t* TextureExtraBytes();
    std::uint32_t TextureExtraCount();
    const std::uint16_t* TextureRleData();

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};

// Two 16-bit values: a point or a size.
struct Point16 {
    std::uint16_t x;  // +0x00
    std::uint16_t y;  // +0x02

    Point16* Add(Point16* out, const Point16* other);
    Point16* Construct(std::uint32_t x, std::uint32_t y);
    Point16* Negate(Point16* out);

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};

// A frame record of a sequence (24 bytes in the file), what a SequenceFrame
// is made from.
struct SequenceRecord {
    Point16 offset;                // +0x00
    std::uint32_t bodyId;          // +0x04 animation id (group << 16 | list) or -1
    std::uint32_t colorIndexedId;  // +0x08
    std::uint32_t shadowId;        // +0x0c
    std::uint16_t frame;           // +0x10 image in the body and colour-indexed lists
    std::uint16_t shadowFrame;     // +0x12
    std::uint32_t sound;           // +0x14 low 24 bits sound id, high byte a threshold; -1 none
};
static_assert(sizeof(SequenceRecord) == 24);

// A resolved sequence frame.
struct SequenceFrame {
    Point16 offset;                 // +0x00
    GfxDword body;                  // +0x04
    GfxDword colorIndexed;          // +0x08
    GfxDword shadow;                // +0x0c
    std::uint32_t sound;            // +0x10

    GfxDword* BodyImage(GfxDword* out);
    GfxDword* ColorIndexedImage(GfxDword* out);
    SequenceFrame* Construct(CGraphicsData* gfx, const SequenceRecord* record);
    SequenceFrame* ConstructEmpty();
    std::uint32_t OffsetX();
    std::uint32_t OffsetY();
    GfxDword* ShadowImage(GfxDword* out);
    std::uint32_t SoundHighByte();
    std::uint32_t SoundId();

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(SequenceFrame) == 0x14);

}  // namespace s3re::game::gfx

#include "game/graphics/gfx_dword_methods.h"
#include "game/graphics/sequence_frame_methods.h"
#include "game/graphics/point16_methods.h"

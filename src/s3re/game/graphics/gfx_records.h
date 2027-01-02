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

    void DrawColorIndexed(const ddraw::SurfaceDesc* desc, const Point16* pos, const ClipRect* clip,
                          const std::uint16_t* palette);
    void DrawGuiImage(const ddraw::SurfaceDesc* desc, Point16 pos, ClipRect clip, int brightness);
    void DrawShadow(const ddraw::SurfaceDesc* desc, const Point16* pos, const ClipRect* clip, int shift, int fraction);
    void DrawSprite(const ddraw::SurfaceDesc* desc, const Point16* pos, const ClipRect* clip, int brightness,
                    int fraction);
    const std::uint8_t* GuiExtraBytes();
    int GuiExtraCount();
    const std::uint8_t* GuiRleData();
    bool IsValid() const;
    GfxDword ListImage(int index) const;
    GfxDword ListImageChecked(int index) const;
    Point16 PointAt0() const;
    Point16 PointAt4() const;
    const std::uint8_t* SpriteExtraBytes();
    int SpriteExtraCount();
    const std::uint8_t* SpriteRleData();
    const std::uint8_t* SpriteRleData16();
    int TextureExtraByte(int index);
    const std::uint8_t* TextureExtraBytes();
    int TextureExtraCount();
    const std::uint16_t* TextureRleData();
};

// Two 16-bit values: a point or a size.
struct Point16 {
    std::uint16_t x;  // +0x00
    std::uint16_t y;  // +0x02

    Point16 Add(Point16 other) const;
    Point16 Negate() const;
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
    Point16 offset;         // +0x00
    GfxDword body;          // +0x04
    GfxDword colorIndexed;  // +0x08
    GfxDword shadow;        // +0x0c
    int sound;              // +0x10

    GfxDword BodyImage();
    GfxDword ColorIndexedImage();
    void Construct(CGraphicsData* graphics, const SequenceRecord* record);
    int OffsetX();
    int OffsetY();
    GfxDword ShadowImage();
    int SoundHighByte();
    int SoundId();
};

}  // namespace s3re::game::gfx

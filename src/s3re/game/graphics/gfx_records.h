#pragma once

// The small value objects of the graphics data.

#include "game/class_types.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game::gfx {

// A clip rectangle (left/top inclusive, right/bottom exclusive): the RECT of
// the menus' controls, which hand theirs to the drawing code as they are.
using ClipRect = RECT;

#pragma pack(push, 1)

// One reference to an image or image list (the GfxDword object).
struct GfxDword {
    const std::uint8_t* image;  // +0x00 its first byte in a mapped GFX file (null: none)

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::gfx::GfxDword* Construct(const std::uint8_t* value);
    s3re::game::gfx::GfxDword* Construct_609900(const std::uint8_t* value);
    void DrawColorIndexed(const s3re::game::ddraw::SurfaceDesc* desc, const s3re::game::gfx::Point16* pos, const s3re::game::gfx::ClipRect* clip, const std::uint16_t* palette);
    void DrawGuiImage(const s3re::game::ddraw::SurfaceDesc* desc, s3re::game::gfx::Point16 pos, s3re::game::gfx::ClipRect clip, std::uint32_t brightness);
    void DrawShadow(const s3re::game::ddraw::SurfaceDesc* desc, const s3re::game::gfx::Point16* pos, const s3re::game::gfx::ClipRect* clip, std::int32_t shift, std::uint32_t fraction);
    void DrawSprite(const s3re::game::ddraw::SurfaceDesc* desc, const s3re::game::gfx::Point16* pos, const s3re::game::gfx::ClipRect* clip, std::uint32_t brightness, std::uint32_t fraction);
    const std::uint8_t* GuiExtraBytes();
    std::uint32_t GuiExtraCount();
    const std::uint8_t* GuiRleData();
    std::uint32_t IsValid();
    s3re::game::gfx::GfxDword* ListImage(s3re::game::gfx::GfxDword* out, std::uint32_t index);
    s3re::game::gfx::GfxDword* ListImageChecked(s3re::game::gfx::GfxDword* out, std::uint32_t index);
    s3re::game::gfx::GfxDword* ListImageChecked_4b19c0(s3re::game::gfx::GfxDword* out, std::uint32_t index);
    s3re::game::gfx::Point16* PointAt0(s3re::game::gfx::Point16* out);
    s3re::game::gfx::Point16* PointAt4(s3re::game::gfx::Point16* out);
    const std::uint8_t* SpriteExtraBytes();
    std::uint32_t SpriteExtraCount();
    const std::uint8_t* SpriteRleData();
    const std::uint8_t* SpriteRleData16();
    std::uint32_t TextureExtraByte(std::uint32_t index);
    const std::uint8_t* TextureExtraBytes();
    std::uint32_t TextureExtraCount();
    const std::uint16_t* TextureRleData();
    // </generated methods>
};

// Two 16-bit values: a point or a size.
struct Point16 {
    std::uint16_t x;  // +0x00
    std::uint16_t y;  // +0x02

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::gfx::Point16* Add(s3re::game::gfx::Point16* out, const s3re::game::gfx::Point16* other);
    s3re::game::gfx::Point16* Construct(std::uint32_t x, std::uint32_t y);
    s3re::game::gfx::Point16* Negate(s3re::game::gfx::Point16* out);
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

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::gfx::GfxDword* BodyImage(s3re::game::gfx::GfxDword* out);
    s3re::game::gfx::GfxDword* ColorIndexedImage(s3re::game::gfx::GfxDword* out);
    s3re::game::gfx::SequenceFrame* Construct(s3re::game::gfx::CGraphicsData* gfx, const s3re::game::gfx::SequenceRecord* record);
    s3re::game::gfx::SequenceFrame* ConstructEmpty();
    std::uint32_t OffsetX();
    std::uint32_t OffsetY();
    s3re::game::gfx::GfxDword* ShadowImage(s3re::game::gfx::GfxDword* out);
    std::uint32_t SoundHighByte();
    std::uint32_t SoundId();
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || sizeof(SequenceFrame) == 0x14);

#pragma pack(pop)

}  // namespace s3re::game::gfx

#include "game/graphics/gfx_dword_methods.h"
#include "game/graphics/sequence_frame_methods.h"
#include "game/graphics/point16_methods.h"

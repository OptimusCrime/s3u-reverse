// Lookups in the loaded graphics (Dirk\graphicsdata.cpp): the CGraphicsData
// table accessors, the GfxDword image-reference accessors, sequence frames
// and 16-bit points. Formats: re/graphics_formats.md.
//
// A GfxDword is one pointer to an image (or image list) in a mapped GFX
// file (constructor 0x5fc540). Image headers:
//   sprite (16-bit, colour-indexed, shadow): dword 0x0c, Point16 size +4,
//     Point16 offset +8, extra byte count +0xc, extra bytes from +0xd, RLE
//     rows at the next even address;
//   GUI image: size +0, offset +4, count +8, extra from +9;
//   landscape texture: size +0, count +4, extra from +5.
// Image list: dword 0x1402, word 8, byte, count byte +7, dword offsets
//   (relative to the list) from +8.
//
// GfxDword accessors (all thiscall):
//   PointAt4 (0x5f6430) (out), ret 4: *out = dword image+4 (sprite size); EAX = out.
//   SpriteRleData16 (0x5f6440): image + 0xd + byte image+0xc, rounded up to even.
//   IsValid (0x5f6460): image != 0 (EAX 0/1).
//   PointAt0 (0x5f6470) (out), ret 4: *out = dword image+0 (GUI/texture size); EAX = out.
//   GuiExtraBytes (0x5f6480): image + 9. GuiExtraCount (0x5f6490): byte image+8.
//   GuiRleData (0x5f64a0): GuiExtraBytes() + GuiExtraCount(), rounded up to even.
//   TextureExtraBytes (0x5fc550): image + 5. TextureExtraCount (0x5fc560): byte image+4.
//   TextureExtraByte (0x5fc570) (i), ret 4: AL = byte (TextureExtraBytes() + i); the
//     rest of EAX is the upper 24 bits of TextureExtraBytes() (reproduced).
//   TextureRleData (0x5fc580): TextureExtraBytes() + TextureExtraCount(), rounded up to even.
//   ListImage (0x5fc5a0) (out, index), ret 8: *out = list + offsets[index] (no check); EAX = out.
//   SpriteExtraBytes (0x5fc5d0): image + 0xd. SpriteExtraCount (0x5fc5e0): byte image+0xc.
//   ListImageChecked (0x5fcce0) (out, index), ret 8: like ListImage, but index
//     < 0 or >= the count byte +7 gives image 0.
//   SpriteRleData (0x5fcda0): SpriteExtraBytes() + SpriteExtraCount(), rounded up to even.
// CGraphicsData (thiscall; id = group << 16 | index):
//   GetPixelFormat (0x5fa730) (out), ret 4: copies the 32-byte DDPIXELFORMAT +4; EAX = out.
//   LanguageCount (0x5faa50): +0xc3c. SetLanguage (0x5faa60) (l), ret 4: +0xc40 = l; EAX = l.
//   ColorIndexedAnimationPointer (0x5fab50), ShadowAnimationPointer (0x5fabb0)
//     (out, id), ret 8: as AnimationPointer 0x5faaf0 with the tables +0x7dc /
//     +0x8f4 and their own "not found" DebugLog (index >= count; the entry
//     is still read); *out = view + offset; EAX = out.
//   PalettePointer (0x5fac10) (id, brightness), ret 8: view + offsets[index]
//     (offsets[0] if index >= count) + (brightness >> 5) * 0x200.
//   GuiImagePointerAt (0x5faca0) (out, id, add), ret 0xc: entry (index +
//     add) of the GUI image table, no check; EAX = out.
//   LandscapeTexturePointer (0x5face0) (out, id), ret 8: entry of the
//     texture table +0x6c4, no check; EAX = out.
//   GetSequenceFrame (0x5fad50) (out, id, frame), ret 0xc: the 24-byte frame
//     record (view + sequences[index] + 4 + frame * 24) resolved by the
//     SequenceFrame constructor into a stack temporary and copied (5 dwords)
//     to out; EAX = out.
// SequenceFrame (0x14 bytes: Point16 offset, body image, colour-indexed
//   image, shadow image, sound dword):
//   SequenceFrame_default (0x5fd7d0): offset (0, 0), the three images 0;
//     the sound (+0x10) is left alone; EAX = this.
//   SequenceFrame (0x5fd800) (gfx, record), ret 8: as the default, then the
//     offset dword from the record; for each id that isn't -1: the body
//     from AnimationPointer + frame word +0x10 (image 0 if the frame is past
//     the list's count), the colour-indexed image from
//     ColorIndexedAnimationPointer + ListImage (frame +0x10, no check), the
//     shadow from ShadowAnimationPointer + ListImageChecked (frame +0x12);
//     sound = record +0x14; EAX = this. Known difference: the original
//     wraps the three lookups in catch(...) handlers that log "GFX: Invalid
//     ... %u or frame %u" (DebugLog, a no-op in the release build) and
//     rethrow; ours has no handlers, so a fault while reading the tables
//     propagates the same way without the log line.
//   OffsetX (0x5fd980) / OffsetY (0x5fd990): AX = word +0 / +2 (the upper
//     half of EAX is the caller's; every caller sign-extends AX).
//   BodyImage, ColorIndexedImage, ShadowImage (0x5fd9a0, 0x5fd9b0, 0x5fd9c0)
//     (out), ret 4: *out = +4 / +8 / +0xc; EAX = out.
//   SoundId (0x5fd9d0): sound & 0xffffff, -1 stays -1.
//   SoundHighByte (0x5fd9f0): sound >> 24, -1 stays -1.
// Point16 (16-bit x, y):
//   Negate (0x5fdad0) (out), ret 4: *out = (-x, -y) built by the Point16
//     constructor 0x5fdab0 on a stack temporary; EAX = out.
//   Add (0x5fdb00) (out, other*), ret 8: *out = (x + other.x, y + other.y),
//     the same way; EAX = out.

#include "game/graphics/gfx_records.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/file_view.h"
#include "game/graphics/gfx_layout.h"
#include "game/graphics/gfx_lookup.h"
#include "game/raw.h"
#include "game/texts.h"
#include "msvc6/leftover_register.h"
#include "msvc6/virtual_class.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace s3re::game {

// Our replacements called here.

namespace {

using gfx::GfxDword;
using gfx::SequenceFrame;
using gfx::Point16;
using gfx::CGraphicsData;

// "No image" in a sequence frame record.
constexpr std::uint32_t kNoImage = 0xffffffffu;
constexpr std::uint32_t kNoSound = 0xffffffffu;

// Each palette has 8 brightness levels of 256 16-bit colours.
constexpr std::uint32_t kPaletteLevelBytes = 0x200;

#pragma pack(push, 1)
struct SpriteHeader {
    std::uint32_t headerSize;  // +0x00 0x0c
    gfx::Point16 size;        // +0x04 width, height
    std::uint32_t offset;      // +0x08 Point16 x, y
    std::uint8_t extraCount;   // +0x0c
};
#pragma pack(pop)
static_assert(offsetof(SpriteHeader, extraCount) == 0x0c);

#pragma pack(push, 1)
struct GuiImageHeader {
    gfx::Point16 size;        // +0x00 width, height
    std::uint32_t offset;      // +0x04 Point16 x, y
    std::uint8_t extraCount;   // +0x08
};
#pragma pack(pop)
static_assert(offsetof(GuiImageHeader, extraCount) == 0x08);

#pragma pack(push, 1)
struct TextureHeader {
    gfx::Point16 size;        // +0x00 width, height
    std::uint8_t extraCount;   // +0x04
};
#pragma pack(pop)
static_assert(offsetof(TextureHeader, extraCount) == 0x04);

using gfx::ImageList;

using gfx::SequenceRecord;

// A sequence: the frame count, then the frame records.
constexpr std::uint32_t kSequenceRecordsOffset = 4;

// Run-length rows start at even addresses.
constexpr std::size_t kRowAlignment = 2;

// An image's run-length rows: they follow its extra bytes, at an even address.
const void* RleRows(const std::uint8_t* extraEnd) {
    void* rows = const_cast<std::uint8_t*>(extraEnd);
    std::size_t space = kRowAlignment;
    return std::align(kRowAlignment, 0, rows, space);
}

// GfxDword::Construct (0x5fc540) on a temporary: the value it stores.
const std::uint8_t* ImagePointer(const std::uint8_t* value) {
    GfxDword temporary;
    temporary.Construct(value);
    return temporary.image;
}

// Point16::Point16 (0x5fdab0) on a temporary.
gfx::Point16 MakePoint16(std::uint32_t x, std::uint32_t y) {
    gfx::Point16 temporary;
    temporary.Construct(x, y);
    return temporary;
}

}  // namespace

// ---------------------------------------------------------------------------
// GfxDword accessors
// ---------------------------------------------------------------------------

S3RE_METHOD(0x005f6430, gfx::GfxDword::PointAt4);

// Purpose: a sprite's size (width, height) for drawing and clipping.
s3re::game::gfx::Point16* gfx::GfxDword::PointAt4(s3re::game::gfx::Point16* out) {
    *out = gfx::RecordOf<SpriteHeader>(*this)->size;
    return out;
}

S3RE_METHOD(0x005f6440, gfx::GfxDword::SpriteRleData16);

// Purpose: where a 16-bit sprite's RLE rows start (after its header and
// extra bytes).
const std::uint8_t* gfx::GfxDword::SpriteRleData16() {
    return static_cast<const std::uint8_t*>(
        RleRows(image + sizeof(SpriteHeader) + gfx::RecordOf<SpriteHeader>(*this)->extraCount));
}

S3RE_METHOD(0x005f6460, gfx::GfxDword::IsValid);

// Purpose: whether an image reference is set.
std::uint32_t gfx::GfxDword::IsValid() {
    return image != 0 ? 1 : 0;
}

S3RE_METHOD(0x005f6470, gfx::GfxDword::PointAt0);

// Purpose: a GUI image's or texture's size (width, height).
s3re::game::gfx::Point16* gfx::GfxDword::PointAt0(s3re::game::gfx::Point16* out) {
    *out = gfx::RecordOf<GuiImageHeader>(*this)->size;
    return out;
}

S3RE_METHOD(0x005f6480, gfx::GfxDword::GuiExtraBytes);

// Purpose: the extra bytes of a GUI image (after its header).
const std::uint8_t* gfx::GfxDword::GuiExtraBytes() {
    return image + sizeof(GuiImageHeader);
}

S3RE_METHOD(0x005f6490, gfx::GfxDword::GuiExtraCount);

// Purpose: the number of extra bytes of a GUI image.
std::uint32_t gfx::GfxDword::GuiExtraCount() {
    return gfx::RecordOf<GuiImageHeader>(*this)->extraCount;
}

S3RE_METHOD(0x005f64a0, gfx::GfxDword::GuiRleData);

// Purpose: where a GUI image's RLE rows start.
const std::uint8_t* gfx::GfxDword::GuiRleData() {
    const std::uint8_t* const extra = GuiExtraBytes();
    return static_cast<const std::uint8_t*>(RleRows(extra + GuiExtraCount()));
}

S3RE_METHOD(0x005fc550, gfx::GfxDword::TextureExtraBytes);

// Purpose: the extra bytes of a landscape texture (after its header).
const std::uint8_t* gfx::GfxDword::TextureExtraBytes() {
    return image + sizeof(TextureHeader);
}

S3RE_METHOD(0x005fc560, gfx::GfxDword::TextureExtraCount);

// Purpose: the number of extra bytes of a landscape texture.
std::uint32_t gfx::GfxDword::TextureExtraCount() {
    return gfx::RecordOf<TextureHeader>(*this)->extraCount;
}

S3RE_METHOD(0x005fc570, gfx::GfxDword::TextureExtraByte);

// Purpose: one extra byte of a landscape texture (the landscape code reads
// them one by one, probably colour or blending information).
std::uint32_t gfx::GfxDword::TextureExtraByte(std::uint32_t index) {
    const std::uint8_t* const extra = TextureExtraBytes();
    // AL is the byte; the rest of EAX is left from the pointer, as the original.
    return msvc6::ByteOverLeftover(extra, extra[index]);
}

S3RE_METHOD(0x005fc580, gfx::GfxDword::TextureRleData);

// Purpose: where a landscape texture's RLE rows start.
const std::uint16_t* gfx::GfxDword::TextureRleData() {
    const std::uint8_t* const extra = TextureExtraBytes();
    return static_cast<const std::uint16_t*>(RleRows(extra + TextureExtraCount()));
}

S3RE_METHOD(0x005fc5a0, gfx::GfxDword::ListImage);

// Purpose: picks one image of an image list (no range check).
s3re::game::gfx::GfxDword* gfx::GfxDword::ListImage(s3re::game::gfx::GfxDword* out, std::uint32_t index) {
    const std::uint8_t* const list = image;
    out->image = ImagePointer(list + gfx::RecordOf<ImageList>(*this)->offsets[index]);
    return out;
}

S3RE_METHOD(0x005fc5d0, gfx::GfxDword::SpriteExtraBytes);

// Purpose: the extra bytes of a sprite (after its header).
const std::uint8_t* gfx::GfxDword::SpriteExtraBytes() {
    return image + sizeof(SpriteHeader);
}

S3RE_METHOD(0x005fc5e0, gfx::GfxDword::SpriteExtraCount);

// Purpose: the number of extra bytes of a sprite.
std::uint32_t gfx::GfxDword::SpriteExtraCount() {
    return gfx::RecordOf<SpriteHeader>(*this)->extraCount;
}

S3RE_METHOD(0x005fcce0, gfx::GfxDword::ListImageChecked);

// Purpose: picks one image of an image list, image 0 if the index is out
// of range.
s3re::game::gfx::GfxDword* gfx::GfxDword::ListImageChecked(s3re::game::gfx::GfxDword* out,
                                                   std::uint32_t index) {
    const std::uint8_t* const list = image;
    const std::int32_t signedIndex = static_cast<std::int32_t>(index);
    const bool inRange =
        signedIndex >= 0 && signedIndex < static_cast<std::int32_t>(gfx::RecordOf<ImageList>(*this)->count);
    out->image = ImagePointer(list + gfx::RecordOf<ImageList>(*this)->offsets[inRange ? index : 0]);
    return out;
}

S3RE_METHOD(0x004b19c0, gfx::GfxDword::ListImageChecked_4b19c0);

// Purpose: the same as ListImageChecked, a copy in Volker\DrawBuilding.cpp's
// object file that stores the image without the GfxDword constructor (the
// building, settler and frame drawers call it).
s3re::game::gfx::GfxDword* gfx::GfxDword::ListImageChecked_4b19c0(s3re::game::gfx::GfxDword* out,
                                                          std::uint32_t index) {
    const std::uint8_t* const list = image;
    const std::int32_t signedIndex = static_cast<std::int32_t>(index);
    const bool inRange =
        signedIndex >= 0 && signedIndex < static_cast<std::int32_t>(gfx::RecordOf<ImageList>(*this)->count);
    out->image = list + gfx::RecordOf<ImageList>(*this)->offsets[inRange ? index : 0];
    return out;
}

S3RE_METHOD(0x005fcda0, gfx::GfxDword::SpriteRleData);

// Purpose: where a colour-indexed or shadow sprite's RLE rows start.
const std::uint8_t* gfx::GfxDword::SpriteRleData() {
    const std::uint8_t* const extra = SpriteExtraBytes();
    return static_cast<const std::uint8_t*>(RleRows(extra + SpriteExtraCount()));
}

// ---------------------------------------------------------------------------
// CGraphicsData accessors
// ---------------------------------------------------------------------------

namespace {

std::uint32_t GroupOf(std::uint32_t id) {
    return id >> 16;
}
std::uint32_t IndexOf(std::uint32_t id) {
    return id & 0xffff;
}

// ColorIndexedAnimationPointer / ShadowAnimationPointer: the image list's
// address, after the (only logged) range check.
const std::uint8_t* CheckedListPointer(const CGraphicsData* gfx, const gfx::OffsetTable* const (&tables)[gfx::kGroups],
                                       const GameText& notFound, std::uint32_t id) {
    const std::uint32_t group = GroupOf(id);
    const std::uint32_t index = IndexOf(id);
    if (index >= tables[group]->count) {
        GameDebugLog(notFound, group, index);
    }
    // Read again after the call, as the original does.
    return ImagePointer(gfx::ImageAddress(gfx->views[group], tables[group]->offsets[index]));
}

}  // namespace

S3RE_METHOD(0x005fa730, gfx::CGraphicsData::GetPixelFormat);

// Purpose: the pixel format the graphics files were loaded for.
ddraw::PixelFormat* gfx::CGraphicsData::GetPixelFormat(ddraw::PixelFormat* out) {
    *out = pixelFormat;
    return out;
}

S3RE_METHOD(0x005faa50, gfx::CGraphicsData::LanguageCount);

// Purpose: how many languages the loaded text files have.
std::uint32_t gfx::CGraphicsData::LanguageCount() {
    return languageCount;
}

S3RE_METHOD(0x005faa60, gfx::CGraphicsData::SetLanguage);

// Purpose: chooses the language of the game texts.
void gfx::CGraphicsData::SetLanguage(std::uint32_t language) {
    this->language = language;
}

S3RE_METHOD(0x005fab50, gfx::CGraphicsData::ColorIndexedAnimationPointer);

// Purpose: the image list of an animation's player-colour layer.
s3re::game::gfx::GfxDword* gfx::CGraphicsData::ColorIndexedAnimationPointer(s3re::game::gfx::GfxDword* out,
                                                                    std::uint32_t id) {
    const CGraphicsData* const gfx = this;
    out->image = CheckedListPointer(gfx, gfx->colorIndexedTables, texts::kColorIndexedAnimationNotFound, id);
    return out;
}

S3RE_METHOD(0x005fabb0, gfx::CGraphicsData::ShadowAnimationPointer);

// Purpose: the image list of an animation's shadows.
s3re::game::gfx::GfxDword* gfx::CGraphicsData::ShadowAnimationPointer(s3re::game::gfx::GfxDword* out,
                                                              std::uint32_t id) {
    const CGraphicsData* const gfx = this;
    out->image = CheckedListPointer(gfx, gfx->shadowTables, texts::kShadowAnimationNotFound, id);
    return out;
}

S3RE_METHOD(0x005fac10, gfx::CGraphicsData::PalettePointer);

// Purpose: the 256 colours of a palette at a brightness (for the
// colour-indexed player-colour layers).
const std::uint16_t* gfx::CGraphicsData::PalettePointer(std::uint32_t id,
                                                      std::uint32_t brightness) {
    const CGraphicsData* const gfx = this;
    const std::uint32_t group = GroupOf(id);
    std::uint32_t index = IndexOf(id);
    const gfx::PaletteTable* const table = gfx->paletteTables[group];
    if (index >= table->count) {
        index = 0;
    }
    return AtFileOffset<std::uint16_t>(gfx->views[group],
                                       table->offsets[index] + (brightness >> 5) * kPaletteLevelBytes);
}

S3RE_METHOD(0x005faca0, gfx::CGraphicsData::GuiImagePointerAt);

// Purpose: a GUI image a given number of entries after another (e.g. the
// states of a button).
s3re::game::gfx::GfxDword* gfx::CGraphicsData::GuiImagePointerAt(s3re::game::gfx::GfxDword* out,
                                                         std::uint32_t id, std::uint32_t add) {
    const CGraphicsData* const gfx = this;
    const std::uint32_t group = GroupOf(id);
    out->image = gfx::ImageAddress(gfx->views[group], gfx->guiImageTables[group]->offsets[IndexOf(id) + add]);
    return out;
}

S3RE_METHOD(0x005face0, gfx::CGraphicsData::LandscapeTexturePointer);

// Purpose: a landscape texture (128 x 128 tile graphics).
s3re::game::gfx::GfxDword* gfx::CGraphicsData::LandscapeTexturePointer(s3re::game::gfx::GfxDword* out,
                                                               std::uint32_t id) {
    const CGraphicsData* const gfx = this;
    const std::uint32_t group = GroupOf(id);
    out->image =
        ImagePointer(gfx::ImageAddress(gfx->views[group], gfx->landscapeTextureTables[group]->offsets[IndexOf(id)]));
    return out;
}

S3RE_METHOD(0x005fad50, gfx::CGraphicsData::GetSequenceFrame);

// Purpose: one frame of an animation sequence (a settler's walk or work
// cycle): its offset, body, player-colour and shadow images and sound.
s3re::game::gfx::SequenceFrame* gfx::CGraphicsData::GetSequenceFrame(s3re::game::gfx::SequenceFrame* out,
                                                        std::uint32_t id, std::uint32_t frame) {
    const CGraphicsData* const gfx = this;
    const std::uint32_t group = GroupOf(id);
    const auto* const record =
        AtFileOffset<SequenceRecord>(gfx->views[group], gfx->sequenceTables[group]->sequences[IndexOf(id)] +
                                                            kSequenceRecordsOffset + frame * sizeof(SequenceRecord));
    SequenceFrame temporary;
    *out = *temporary.Construct(this, record);
    return out;
}

// ---------------------------------------------------------------------------
// SequenceFrame and Point16
// ---------------------------------------------------------------------------

namespace {

// The part both constructors share (0x5fd7d0, 0x5fd823..0x5fd83c).
void ClearSequenceFrame(SequenceFrame* frame) {
    frame->offset.Construct(0, 0);
    frame->body.image = nullptr;
    frame->colorIndexed.Construct(nullptr);
    frame->shadow.Construct(nullptr);
}

}  // namespace

S3RE_METHOD(0x005fd7d0, gfx::SequenceFrame::ConstructEmpty);

// Purpose: an empty sequence frame (no images).
s3re::game::gfx::SequenceFrame* gfx::SequenceFrame::ConstructEmpty() {
    ClearSequenceFrame(this);
    return this;
}

S3RE_METHOD(0x005fd800, gfx::SequenceFrame::Construct);

// Purpose: resolves a frame record of an animation sequence into the
// images to draw (body, player colour, shadow) and its sound.
s3re::game::gfx::SequenceFrame* gfx::SequenceFrame::Construct(s3re::game::gfx::CGraphicsData* gfx,
                                                     const s3re::game::gfx::SequenceRecord* record) {
    SequenceFrame* const frame = this;
    CGraphicsData* const graphics = gfx;
    ClearSequenceFrame(frame);
    frame->offset = record->offset;
    if (record->bodyId != kNoImage) {
        const std::uint32_t index = record->frame;
        GfxDword list;
        const GfxDword* const listRef = graphics->AnimationPointer(&list, record->bodyId);
        const ImageList* const images = gfx::RecordOf<ImageList>(*listRef);
        // Inlined ListImageChecked (the index is a zero-extended word, never negative).
        const std::uint32_t chosen = index < images->count ? index : 0;
        frame->body.image = listRef->image + images->offsets[chosen];
    }
    if (record->colorIndexedId != kNoImage) {
        GfxDword list;
        GfxDword image;
        GfxDword* const listRef = graphics->ColorIndexedAnimationPointer(&list, record->colorIndexedId);
        const GfxDword* const result = listRef->ListImage(&image, record->frame);
        frame->colorIndexed = *result;
    }
    if (record->shadowId != kNoImage) {
        GfxDword list;
        GfxDword image;
        GfxDword* const listRef = graphics->ShadowAnimationPointer(&list, record->shadowId);
        const GfxDword* const result = listRef->ListImageChecked(&image, record->shadowFrame);
        frame->shadow = *result;
    }
    frame->sound = record->sound;
    return this;
}

S3RE_METHOD(0x005fd980, gfx::SequenceFrame::OffsetX);

// Purpose: the x offset of a sequence frame (where to draw it relative to
// the settler).
std::uint32_t gfx::SequenceFrame::OffsetX() {
    // Only AX is defined (callers sign-extend it).
    return offset.x;
}

S3RE_METHOD(0x005fd990, gfx::SequenceFrame::OffsetY);

// Purpose: the y offset of a sequence frame.
std::uint32_t gfx::SequenceFrame::OffsetY() {
    return offset.y;
}

S3RE_METHOD(0x005fd9a0, gfx::SequenceFrame::BodyImage);

// Purpose: the body image of a sequence frame.
s3re::game::gfx::GfxDword* gfx::SequenceFrame::BodyImage(s3re::game::gfx::GfxDword* out) {
    *out = body;
    return out;
}

S3RE_METHOD(0x005fd9b0, gfx::SequenceFrame::ColorIndexedImage);

// Purpose: the player-colour image of a sequence frame.
s3re::game::gfx::GfxDword* gfx::SequenceFrame::ColorIndexedImage(s3re::game::gfx::GfxDword* out) {
    *out = colorIndexed;
    return out;
}

S3RE_METHOD(0x005fd9c0, gfx::SequenceFrame::ShadowImage);

// Purpose: the shadow image of a sequence frame.
s3re::game::gfx::GfxDword* gfx::SequenceFrame::ShadowImage(s3re::game::gfx::GfxDword* out) {
    *out = shadow;
    return out;
}

S3RE_METHOD(0x005fd9d0, gfx::SequenceFrame::SoundId);

// Purpose: the sound a sequence frame plays (-1: none).
std::uint32_t gfx::SequenceFrame::SoundId() {
    const std::uint32_t sound = this->sound;
    return sound == kNoSound ? kNoSound : sound & 0xffffff;
}

S3RE_METHOD(0x005fd9f0, gfx::SequenceFrame::SoundHighByte);

// Purpose: the high byte of a sequence frame's sound (probably a chance or
// distance threshold for playing it; -1: none).
std::uint32_t gfx::SequenceFrame::SoundHighByte() {
    const std::uint32_t sound = this->sound;
    return sound == kNoSound ? kNoSound : sound >> 24;
}

S3RE_METHOD(0x005fdad0, gfx::Point16::Negate);

// Purpose: the negated point (e.g. to undo a drawing offset).
s3re::game::gfx::Point16* gfx::Point16::Negate(s3re::game::gfx::Point16* out) {
    const Point16* const point = this;
    *out = MakePoint16(static_cast<std::uint16_t>(0 - point->x), static_cast<std::uint16_t>(0 - point->y));
    return out;
}

S3RE_METHOD(0x005fdb00, gfx::Point16::Add);

// Purpose: the sum of two points (a position plus an offset).
s3re::game::gfx::Point16* gfx::Point16::Add(s3re::game::gfx::Point16* out, const s3re::game::gfx::Point16* other) {
    const Point16* const point = this;
    *out = MakePoint16(static_cast<std::uint16_t>(other->x + point->x),
                       static_cast<std::uint16_t>(other->y + point->y));
    return out;
}

}  // namespace s3re::game

#pragma once

// The loaded graphics (CGraphicsData) and the per-group tables they point into. The game holds one instance
// (g_graphicsData); the simulation reads it for animation lengths.
//
// Every per-group array has 70 entries. The group number is never checked, as in the original.

#include "containers/vector.h"
#include "game/graphics/gfx_records.h"
#include "game/graphics/direct_draw.h"
#include "game/class_types.h"
#include "game/framework/thread_layout.h"
#include "game/framework/framework_layout.h"
#include "game/strings.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game::gfx {

constexpr std::size_t kGroups = 70;

// A group's text table (CGraphicsData::textTables; read by
// CGraphicsData::TextAddress 0x5faaa0; groups 07/08/09/99): texts per
// language, the language count, then one offset (from the group's view) to
// a C string per text, language by language (8 languages, see
// re/graphics_formats.md; was "FrameTable" with frames per variant).
struct TextTable {
    std::uint32_t magic;             // +0x00 0x1904
    std::uint32_t size;              // +0x04 the table's bytes
    std::uint16_t textsPerLanguage;  // +0x08
    std::uint16_t languages;         // +0x0a (8)
    std::uint32_t offsets[1];        // +0x0c variable length: [textsPerLanguage * language + text]
};
static_assert(offsetof(TextTable, textsPerLanguage) == 0x08);
static_assert(offsetof(TextTable, languages) == 0x0a);
static_assert(offsetof(TextTable, offsets) == 0x0c);

// A table of per-frame offsets (from the group's view) with a count:
// CGraphicsData::animationTables (CGraphicsData::AnimationPointer 0x5faaf0
// checks the count), colorIndexedTables and shadowTables (the same check),
// guiImageTables and landscapeTextureTables (no check).
struct OffsetTable {
    std::uint32_t magic;       // +0x00 a number per kind of table (re/graphics_formats.md)
    std::uint16_t size;        // +0x04 the table's bytes
    std::uint16_t count;       // +0x06 (the animation table's number of entries)
    std::uint32_t offsets[1];  // +0x08 variable length
};
static_assert(offsetof(OffsetTable, count) == 0x06);
static_assert(offsetof(OffsetTable, offsets) == 0x08);

// A group's palette table (group 01; read by CGraphicsData::PalettePointer): like OffsetTable with one more number
// (0x100) before the offsets. Each palette is 8 brightness levels of 256 16-bit colours (0x200 bytes per level).
struct PaletteTable {
    std::uint32_t magic;       // +0x00 0x2607
    std::uint16_t size;        // +0x04 the table's bytes
    std::uint16_t count;       // +0x06 number of palettes (20 in siedler3_01)
    std::uint32_t unk08;       // +0x08 0x100 in the files
    std::uint32_t offsets[1];  // +0x0c variable length
};
static_assert(offsetof(PaletteTable, count) == 0x06);
static_assert(offsetof(PaletteTable, offsets) == 0x0c);

// A group's sequence table (CGraphicsData::sequenceTables;
// CGraphicsData::SequenceFrameCount 0x5fad20): per sequence (animation) the address of its header, relative to
// the group's view (the view is added); the header's first word is the
// number of frames.
struct SequenceTable {
    std::uint32_t magic;         // +0x00 0x21702
    std::uint16_t size;          // +0x04 the table's bytes
    std::uint16_t count;         // +0x06
    std::uint32_t sequences[1];  // +0x08 variable length
};
static_assert(offsetof(SequenceTable, sequences) == 0x08);

// DirectDraw's DDSURFACEDESC as the drawing code uses it (passed by
// pointer to the Draw* functions and by value to the blitters).
using ddraw::SurfaceDesc;

inline constexpr std::uint32_t kCurrentLanguage = 0xffffffffu;  // TextAddress's language

// CGraphicsData (RTTI; base Win32::CObject), 0xc44 bytes.
// RTTI base: Win32::CObject (re/classes.json).
struct CGraphicsData : framework::CObject {
    CGraphicsData();  // 0x5f67c0
    CGraphicsData(const CGraphicsData&) = delete;
    ~CGraphicsData() noexcept(false) override;  // 0x5f68b0

    // +0x004 the DDPIXELFORMAT the files were opened for
    ddraw::PixelFormat pixelFormat;
    std::string name;  // +0x024 probably the GFX folder or file name
    // +0x034 size of each group's file (CFile::GetSize); not cleared by Close
    std::uint32_t fileSizes[kGroups];
    framework::CFileMapping mappings[kGroups];    // +0x14c a mapping per group
    std::uint8_t* views[kGroups];                 // +0x264 the group's mapped file view (null: not loaded); every
                                                  //        table offset is relative to it
    const TextTable* textTables[kGroups];         // +0x37c texts (8 languages)
    const OffsetTable* animationTables[kGroups];  // +0x494
    const OffsetTable* guiImageTables[kGroups];   // +0x5ac GUI image tables (GUI groups only), read by GuiImagePointer
    // +0x6c4 landscape textures (group 00; LandscapeTexturePointer)
    const OffsetTable* landscapeTextureTables[kGroups];
    const OffsetTable* colorIndexedTables[kGroups];  // +0x7dc image lists of 8-bit player-colour sprites
    const OffsetTable* shadowTables[kGroups];        // +0x8f4 image lists of shadow masks
    const PaletteTable* paletteTables[kGroups];      // +0xa0c palettes (group 01; PalettePointer)
    const SequenceTable* sequenceTables[kGroups];    // +0xb24
    std::uint32_t languageCount;                     // +0xc3c zeroed by the constructor and Close
    std::uint32_t language;                          // +0xc40 the current language (TextAddress uses it for -1)

    GfxDword AnimationPointer(std::uint32_t id);
    void Close();
    GfxDword ColorIndexedAnimationPointer(std::uint32_t id);
    void DetachFromMedium(bool always);
    const ddraw::PixelFormat& GetPixelFormat() const { return pixelFormat; }
    SequenceFrame GetSequenceFrame(std::uint32_t id, std::uint32_t frame);
    GfxDword GuiImagePointer(std::uint32_t id);
    GfxDword GuiImagePointerAt(std::uint32_t id, std::uint32_t add);
    GfxDword LandscapeTexturePointer(std::uint32_t id);
    std::uint32_t LanguageCount();
    void Open(const void* format, const std::string& basePath, std::uint32_t detachMode, std::uint32_t groupSet);
    const std::uint16_t* PalettePointer(std::uint32_t id, std::uint32_t brightness);
    std::uint16_t SequenceFrameCount(std::uint32_t id);
    void SetLanguage(std::uint32_t language);
    GfxDword ShadowAnimationPointer(std::uint32_t id);

    const char* TextAddress(std::uint32_t id, std::uint32_t language = kCurrentLanguage);
    // A game text in the current language ("" when there is none).
    std::string Text(std::uint32_t id) { return OrEmpty(TextAddress(id)); }

    std::string FindDirectoryContainingFile(containers::Vector<std::string>& folders, const std::string* file);
};

// The image or list `offset` bytes into a mapped file, as GfxDword::image
// refers to it.
inline const std::uint8_t* ImageAddress(const std::uint8_t* view, std::uint32_t offset) { return view + offset; }

}  // namespace s3re::game::gfx

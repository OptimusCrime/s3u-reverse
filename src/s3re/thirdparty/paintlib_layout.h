// The objects of PaintLib (statically linked in S3.EXE; re/picture_code.md):
// the bitmap, the picture decoder, the file source and the exception.
#pragma once

#include <cstddef>
#include <cstdint>

namespace s3re::thirdparty {

#pragma pack(push, 1)

struct CPicDecoder {
    const std::uintptr_t* vtable;  // 0x00
    void* source;                  // 0x04 the CDataSource
    void* bitmap;                  // 0x08 the CBmp
    void* palette;                 // 0x0c
    std::int32_t dest_bpp;         // 0x10
    std::int32_t busy;             // 0x14
};
static_assert(sizeof(CPicDecoder) == 0x18);
static_assert(offsetof(CPicDecoder, dest_bpp) == 0x10);

struct CBmp {
    std::uint32_t vtable;      // 0x00
    std::int32_t width;        // 0x04
    std::int32_t height;       // 0x08
    std::uint16_t bpp;         // 0x0c
    std::uint16_t pad0e;       // 0x0e
    std::uint8_t* palette;     // 0x10 256 RGBA entries
    std::uint8_t* bits;        // 0x14 CAnyBmp
    std::uint32_t alpha;       // 0x18
    std::uint8_t** lines;      // 0x1c CAnyBmp
};
static_assert(offsetof(CBmp, palette) == 0x10);
static_assert(offsetof(CBmp, lines) == 0x1c);

struct CTextException {
    std::uint32_t vtable;  // 0x00
    std::int32_t code;     // 0x04
    char* text;            // 0x08
};
static_assert(sizeof(CTextException) == 0xc);

struct CDataSource {
    std::uint32_t vtable;  // 0x00
    std::uint8_t* data;    // 0x04
    std::uint8_t* cursor;  // 0x08
    char* name;            // 0x0c
    std::uint32_t size;    // 0x10
};
static_assert(sizeof(CDataSource) == 0x14);

struct CFileSource : CDataSource {
    std::uint32_t unk14;   // 0x14
    void* file;            // 0x18
    void* mapping;         // 0x1c
};
static_assert(sizeof(CFileSource) == 0x20);

#pragma pack(pop)

}  // namespace s3re::thirdparty

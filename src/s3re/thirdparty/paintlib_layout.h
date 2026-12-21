// The objects of PaintLib (statically linked in S3.EXE; re/picture_code.md):
// the bitmap, the picture decoder, the file source and the exception.
#pragma once

#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::thirdparty {

#pragma pack(push, 1)

// The classes' virtual functions, in the order of their vtables.
struct CDataSource;
struct CBmp;
struct BmpVirtuals {
    virtual std::uint32_t DeletingDestructor(std::uint32_t flags) = 0;  // +0x00
    virtual std::uint32_t Create(std::int32_t width, std::int32_t height, std::uint32_t bpp, std::uint32_t alpha) = 0;  // +0x04
    virtual std::uint32_t GetMemUsed() = 0;      // +0x08 CAnyBmp (pure in CBmp)
    virtual std::uint32_t GetBytesPerLine() = 0;  // +0x0c
    virtual std::uint32_t InternalCreate(std::int32_t width, std::int32_t height, std::uint32_t bpp,
                                         std::uint32_t alpha) = 0;  // +0x10
    virtual std::uint32_t FreeMembers() = 0;      // +0x14
    virtual std::uint32_t InitLineArray() = 0;    // +0x18
};
struct PicDecoderVirtuals {
    virtual std::uint32_t DeletingDestructor(std::uint32_t flags) = 0;  // +0x00
    virtual void MakeBmpFromFile(const char* name, CBmp* bitmap, std::int32_t bppWanted) = 0;  // +0x04
    virtual void MakeBmp(CDataSource* source, CBmp* bitmap, std::int32_t bppWanted) = 0;      // +0x08
    virtual void DoDecode() = 0;                                        // +0x0c
};
struct TextExceptionVirtuals {
    virtual std::uint32_t DeletingDestructor(std::uint32_t flags) = 0;  // +0x00
    virtual std::int32_t GetCode() const = 0;                           // +0x04
    virtual const char* GetText() const = 0;                            // +0x08
};

// CPicDecoder (vtable 0x65c110) and CPNGDecoder (0x65c0fc); slots checked
// against re/classes.json.
struct CPicDecoder {
    std::uint32_t vtable;          // 0x00
    CDataSource* source;           // 0x04 the CDataSource
    CBmp* bitmap;                  // 0x08
    void* palette;                 // 0x0c
    std::int32_t dest_bpp;         // 0x10
    std::int32_t busy;             // 0x14

    PicDecoderVirtuals& Virtual() { return *reinterpret_cast<PicDecoderVirtuals*>(this); }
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

    // CBmp (vtable 0x65c124) / CAnyBmp (0x65c0dc); slots checked against
    // re/classes.json.
    BmpVirtuals& Virtual() { return *reinterpret_cast<BmpVirtuals*>(this); }
};
static_assert(offsetof(CBmp, palette) == 0x10);
static_assert(offsetof(CBmp, lines) == 0x1c);

struct CTextException {
    std::uint32_t vtable;  // 0x00
    std::int32_t code;     // 0x04
    char* text;            // 0x08
};
static_assert(sizeof(CTextException) == 0xc);

// CDataSource (vtable 0x65c608) and CFileSource (0x65c1a4): real C++
// virtual classes (msvc6/virtual_class.h, docs/virtual_classes_plan.md),
// slots in the order of re/classes.json: 0 the deleting destructor, 1
// Attach, 2 Close, 3 Open (CFileSource). Bodies: paintlib.cpp and
// paintlib2.cpp, whose hooked functions (CDataSource_Construct, ...) call
// these members.
struct CDataSource {
    S3RE_GAME_HEAP_OPERATORS

    CDataSource();                                    // 0x5b03f0
    virtual ~CDataSource() noexcept(false);           // 0x5b0460; slot 0: 0x5b0410
    virtual std::uint8_t* Attach(const char* name, std::uint8_t* data, std::uint32_t size);  // slot 1: 0x5b04a0
    virtual std::uint32_t Close();                    // slot 2: 0x5b0500

    std::uint8_t* data;    // 0x04
    std::uint8_t* cursor;  // 0x08
    char* name;            // 0x0c
    std::uint32_t size;    // 0x10
};
static_assert(sizeof(CDataSource) == 0x14);
static_assert(offsetof(CDataSource, data) == 0x04);
static_assert(offsetof(CDataSource, size) == 0x10);

struct CFileSource : CDataSource {
    CFileSource();                                    // 0x5a9b90
    ~CFileSource() noexcept(false) override;          // 0x5a9bd0; slot 0: 0x5a9bb0
    std::uint32_t Close() override;                   // slot 2: 0x5a9de0
    virtual std::uint32_t Open(const char* name);     // slot 3: 0x5a9c60

    std::uint32_t unk14;   // 0x14
    void* file;            // 0x18
    void* mapping;         // 0x1c
};
static_assert(sizeof(CFileSource) == 0x20);
static_assert(offsetof(CFileSource, file) == 0x18);

#pragma pack(pop)

}  // namespace s3re::thirdparty

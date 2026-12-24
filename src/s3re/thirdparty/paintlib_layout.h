// The objects of PaintLib (statically linked in S3.EXE; re/picture_code.md):
// the bitmap, the picture decoder, the file source and the exception.
#pragma once

#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

namespace s3re::thirdparty {

#pragma pack(push, 1)

struct CDataSource;

// CBmp (vtable 0x65c124) and CAnyBmp (0x65c0dc): real C++ virtual classes
// (msvc6/virtual_class.h, docs/virtual_classes_plan.md), slots in the order
// of re/classes.json: 0 the deleting destructor, 1 Create, 2 GetMemUsed,
// 3 GetBytesPerLine, 4 InternalCreate, 5 FreeMembers, 6 InitLineArray
// (2-6 pure in CBmp: _purecall 0x61f061 in the original's vtable). Bodies:
// paintlib.cpp, whose hooked functions (CBmp_Create, CAnyBmp_...) call these
// members. CBmp is abstract: C++ builds it only as CAnyBmp's base; its
// hooked constructor CBmp_Construct stores the original's vtable only.
struct CBmp {
    S3RE_GAME_HEAP_OPERATORS

    CBmp();                                           // 0x5a4ce0
    virtual ~CBmp() noexcept(false);                  // 0x5a4d10; slot 0: 0x5a4cf0
    // slot 1: 0x5a4d20. PaintLib's Create and InternalCreate return nothing;
    // Create returns what InternalCreate leaves in EAX (its callers ignore it).
    virtual std::uint32_t Create(std::int32_t width, std::int32_t height, std::uint32_t bpp, std::uint32_t alpha);
    virtual std::uint32_t GetMemUsed() = 0;           // slot 2
    virtual std::uint32_t GetBytesPerLine() = 0;      // slot 3
    virtual std::uint32_t InternalCreate(std::int32_t width, std::int32_t height, std::uint32_t bpp,
                                         std::uint32_t alpha) = 0;  // slot 4
    virtual void FreeMembers() = 0;                   // slot 5
    virtual std::uint32_t InitLineArray() = 0;        // slot 6

    void InitLocals(std::int32_t width, std::int32_t height, std::uint32_t bpp, std::uint32_t alpha);  // 0x5a4d50

    std::int32_t width;        // 0x04
    std::int32_t height;       // 0x08
    std::uint16_t bpp;         // 0x0c
    std::uint16_t pad0e;       // 0x0e
    std::uint8_t* palette;     // 0x10 256 RGBA entries
    std::uint8_t* bits;        // 0x14 CAnyBmp
    std::uint32_t alpha;       // 0x18
    std::uint8_t** lines;      // 0x1c CAnyBmp
};
static_assert(sizeof(void*) != 4 || sizeof(CBmp) == 0x20);
static_assert(sizeof(void*) != 4 || offsetof(CBmp, width) == 0x04);
static_assert(sizeof(void*) != 4 || offsetof(CBmp, palette) == 0x10);
static_assert(sizeof(void*) != 4 || offsetof(CBmp, lines) == 0x1c);

struct CAnyBmp : CBmp {
    CAnyBmp();                                        // 0x5a4350
    ~CAnyBmp() noexcept(false) override;              // 0x5a43e0; slot 0: 0x5a43c0
    std::uint32_t GetMemUsed() override;              // slot 2: 0x5a4460
    std::uint32_t GetBytesPerLine() override;         // slot 3: 0x5a44a0
    std::uint32_t InternalCreate(std::int32_t width, std::int32_t height, std::uint32_t bpp,
                                 std::uint32_t alpha) override;  // slot 4: 0x5a44b0
    void FreeMembers() override;                      // slot 5: 0x5a4570
    std::uint32_t InitLineArray() override;           // slot 6: 0x5a4520
};
static_assert(sizeof(void*) != 4 || sizeof(CAnyBmp) == 0x20);

// CPicDecoder (vtable 0x65c110) and CPNGDecoder (0x65c0fc): real C++
// virtual classes, slots in the order of re/classes.json: 0 the deleting
// destructor, 1 MakeBmpFromFile, 2 MakeBmp, 3 DoDecode (CPicDecoder's: the
// shared NoOp 0x59f200). Bodies: paintlib.cpp, paintlib2.cpp,
// paintlib_make_bmp.cpp and paintlib_decode.cpp.
struct CPicDecoder {
    S3RE_GAME_HEAP_OPERATORS

    CPicDecoder();                                    // 0x5a4980
    virtual ~CPicDecoder() noexcept(false);           // 0x5a49d0; slot 0: 0x5a4990
    virtual void MakeBmpFromFile(const char* fileName, CBmp* bitmap, std::int32_t bppWanted);  // slot 1: 0x5a4a00
    virtual void MakeBmp(CDataSource* source, CBmp* bitmap, std::int32_t bppWanted);          // slot 2: 0x5a4ba0
    virtual void DoDecode();                          // slot 3: 0x59f200 (NoOp)

    std::int32_t CalcDestBPP(std::int32_t srcBpp);    // 0x5a4cc0

    CDataSource* source;           // 0x04 the CDataSource
    CBmp* bitmap;                  // 0x08
    void* palette;                 // 0x0c
    std::int32_t dest_bpp;         // 0x10
    std::int32_t busy;             // 0x14
};
static_assert(sizeof(void*) != 4 || sizeof(CPicDecoder) == 0x18);
static_assert(sizeof(void*) != 4 || offsetof(CPicDecoder, source) == 0x04);
static_assert(sizeof(void*) != 4 || offsetof(CPicDecoder, dest_bpp) == 0x10);

struct CPNGDecoder : CPicDecoder {
    CPNGDecoder();                                    // 0x5a45c0
    ~CPNGDecoder() noexcept(false) override;          // 0x5a4600; slot 0: 0x5a45e0
    void DoDecode() override;                         // slot 3: 0x5a4680
};
static_assert(sizeof(void*) != 4 || sizeof(CPNGDecoder) == 0x18);

// CTextException (vtable 0x65c0cc), PaintLib's exception, thrown by value
// (throw info 0x680e88): a real C++ virtual class, slots in the order of
// re/classes.json: 0 the deleting destructor, 1 GetCode, 2 GetText (the
// original's slots 1-2 are functions shared with other classes,
// Folded_GetMember4 0x618250 and 0x451100; ours are members). Bodies:
// paintlib.cpp, paintlib2.cpp. Code that throws it or builds the catch
// object holds msvc6::ObjectBytes<CTextException> and the hooked
// constructors (the thrown object is destroyed through the throw info).
struct CTextException {
    S3RE_GAME_HEAP_OPERATORS

    CTextException(std::int32_t code, const char* text);  // 0x5a4230
    CTextException(const CTextException& other);          // 0x5a42c0
    CTextException& operator=(const CTextException&) = delete;
    virtual ~CTextException() noexcept(false);            // 0x5a4330; slot 0: 0x5a4290
    virtual std::int32_t GetCode() const;                 // slot 1: 0x618250 (shared)
    virtual const char* GetText() const;                  // slot 2: 0x451100 (shared)

    std::int32_t code;     // 0x04
    char* text;            // 0x08 a heap copy (the game's operator new)
};
static_assert(sizeof(void*) != 4 || sizeof(CTextException) == 0xc);
static_assert(sizeof(void*) != 4 || offsetof(CTextException, code) == 0x04);
static_assert(sizeof(void*) != 4 || offsetof(CTextException, text) == 0x08);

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
static_assert(sizeof(void*) != 4 || sizeof(CDataSource) == 0x14);
static_assert(sizeof(void*) != 4 || offsetof(CDataSource, data) == 0x04);
static_assert(sizeof(void*) != 4 || offsetof(CDataSource, size) == 0x10);

struct CFileSource : CDataSource {
    CFileSource();                                    // 0x5a9b90
    ~CFileSource() noexcept(false) override;          // 0x5a9bd0; slot 0: 0x5a9bb0
    std::uint32_t Close() override;                   // slot 2: 0x5a9de0
    virtual std::uint32_t Open(const char* name);     // slot 3: 0x5a9c60

    std::uint32_t unk14;   // 0x14
    void* file;            // 0x18
    void* mapping;         // 0x1c
};
static_assert(sizeof(void*) != 4 || sizeof(CFileSource) == 0x20);
static_assert(sizeof(void*) != 4 || offsetof(CFileSource, file) == 0x18);

#pragma pack(pop)

}  // namespace s3re::thirdparty

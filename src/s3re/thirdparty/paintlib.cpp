// PaintLib (Ulrich von Zadow, about 1998), statically linked into S3.EXE:
// the bitmap and decoder classes around its PNG decoder (re/picture_code.md;
// class names from the RTTI, method names PaintLib's). Only the online
// lobby's banner (Banner\Banner.png) is decoded with it. Member functions are
// __thiscall (written as __fastcall with the dummy EDX).
//
// CPicDecoder (vtable 0x65c110): +0x10 the destination bits per pixel.
//   CPicDecoder (0x005a4980): vtable, +0x14 = 0.
//   ~CPicDecoder (0x005a49d0): frees PaintLib's trace file name (global
//     0x7e8bbc) and clears it; scalar_deleting_destructor (0x005a4990).
//   CalcDestBPP (0x005a4cc0): (srcBPP): if +0x10 is 0, it becomes 8 for
//     srcBPP <= 8 (signed), else 32; returns +0x10.
// CBmp (vtable 0x65c124): +4 width, +8 height, +0xc bits per pixel (16 bit),
//   +0x10 palette (256 RGBA entries), +0x18 alpha flag.
//   CBmp (0x005a4ce0), ~CBmp (0x005a4d10), scalar_deleting_destructor
//   (0x005a4cf0).
//   Create (0x005a4d20): (width, height, bpp, alpha): virtual freeMembers
//     (+0x14), then virtual internalCreate (+0x10); returns its EAX.
//   initLocals (0x005a4d50): stores the four values, calls virtual
//     initLineArray (+0x18), and below 16 bits fills a grey palette of 2^bpp
//     entries (2^24 for 32; bpp re-read after the call, the palette pointer
//     re-read per entry, entries indexed by the low byte of the counter).
// CAnyBmp (vtable 0x65c0dc), derived from CBmp: +0x14 the pixel bits, +0x1c
//   the line pointer array.
//   CAnyBmp (0x005a4350): bits = new(0x100), palette = new(0x400), then
//     initLocals(16, 16, 8, 0) (the original's SEH frame only unwinds the
//     base class if that throws; it doesn't).
//   ~CAnyBmp (0x005a43e0): freeMembers inlined, then ~CBmp;
//     scalar_deleting_destructor (0x005a43c0).
//   GetMemUsed (0x005a4460): (bpp / 8) * width * height + 0x20 + 0x20, plus
//     4 * 2^bpp palette bytes below 16 bits.
//   GetBytesPerLine (0x005a44a0): (bpp / 8) * width.
//   internalCreate (0x005a44b0): (width, height, bpp, alpha): bits =
//     new((bpp / 8) * width * height), palette = new(0x400) for 8 bits else
//     null, then initLocals.
//   initLineArray (0x005a4520): lines = new(4 * height), one pointer per row
//     (virtual GetBytesPerLine +0xc apart; height, bits and lines re-read per
//     row); returns the bytes per line.
//   freeMembers (0x005a4570): deletes bits, palette (if set) and lines.
// CTextException (vtable 0x65c0cc; a real C++ virtual class,
//   paintlib_layout.h): +4 code, +8 heap copy of the text.
//   ~CTextException (0x005a4330), scalar_deleting_destructor (0x005a4290).
// CDataSource (vtable 0x65c608): +4 data, +8 read cursor, +0xc heap copy of
//   the name, +0x10 size.
//   CDataSource (0x005b03f0): name, data, cursor = 0 (size untouched).
//   ~CDataSource (0x005b0460): if data is set, frees the name and clears
//     name, data and cursor; scalar_deleting_destructor (0x005b0410).
//   Attach (0x005b04a0): (name, data, size): copies the name (strlen + 1
//     bytes, no null check of the allocation), data = cursor = data, size;
//     returns data.
//   Close (0x005b0500; was Release): frees the name, clears name, data
//     and cursor; returns 0. Vtable slot 2, overridden by CFileSource's.

#include "game/globals.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "thirdparty/paintlib_layout.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>
#include <vector>

namespace s3re::thirdparty {

using game::g_paintlibTraceFile;
using msvc6::GameOperatorDelete;
using msvc6::GameOperatorNew;

namespace {

constexpr std::uint32_t kDeleteSelf = 1;            // scalar deleting destructor flag
constexpr std::uint32_t kPaletteBytes = 0x400;      // 256 RGBA entries (x64-ok)
constexpr std::uint32_t kDefaultBitsBytes = 0x100;  // CAnyBmp's constructor (x64-ok)
constexpr std::int32_t kDefaultSize = 16;
constexpr std::uint16_t kDefaultBpp = 8;
constexpr std::uint16_t kPalettedLimit = 16;        // a palette below 16 bits per pixel
constexpr std::uint32_t kHeaderBytes = 0x20;        // GetMemUsed's two fixed parts

constexpr std::uintptr_t kCBmpInitLocals = 0x005a4d50;

// The copy of a C string on the game's heap (strlen + 1 bytes; the
// allocation is not checked, as in the original).
char* CopyString(const char* text) {
    const std::size_t bytes = std::strlen(text) + 1;
    auto* copy = static_cast<char*>(GameOperatorNew(static_cast<std::uint32_t>(bytes)));
    std::memcpy(copy, text, bytes);
    return copy;
}

}  // namespace

using VoidThisFn = void(__fastcall*)(void* self, void* edx);
using DeletingFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t flags);
using CalcDestBppFn = std::int32_t(__fastcall*)(s3re::thirdparty::CPicDecoder* self, void* edx, std::int32_t srcBpp);
using VoidCreateFn = void(__fastcall*)(void* self, void* edx, std::int32_t width, std::int32_t height,
                                       std::uint32_t bpp, std::uint32_t alpha);
using ValueFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using AttachFn = std::uint8_t*(__fastcall*)(s3re::thirdparty::CDataSource* self, void* edx, const char* name, std::uint8_t* data,
                                            std::uint32_t size);

CPicDecoder* __fastcall CPicDecoder_Construct(CPicDecoder* self, void* edx);
CPicDecoder* __fastcall CPicDecoder_DeletingDestructor(s3re::thirdparty::CPicDecoder* self, void* edx, std::uint32_t flags);
void __fastcall CPicDecoder_Destroy(s3re::thirdparty::CPicDecoder* self, void* edx);
std::int32_t __fastcall CPicDecoder_CalcDestBPP(s3re::thirdparty::CPicDecoder* self, void* edx, std::int32_t srcBpp);
CBmp* __fastcall CBmp_Construct(s3re::thirdparty::CBmp* self, void* edx);
CBmp* __fastcall CBmp_DeletingDestructor(s3re::thirdparty::CBmp* self, void* edx, std::uint32_t flags);
void __fastcall CBmp_Destroy(s3re::thirdparty::CBmp* self, void* edx);
std::uint32_t __fastcall CBmp_Create(s3re::thirdparty::CBmp* self, void* edx, std::int32_t width, std::int32_t height,
                                     std::uint32_t bpp, std::uint32_t alpha);
void __fastcall CBmp_initLocals(s3re::thirdparty::CBmp* self, void* edx, std::int32_t width, std::int32_t height, std::uint32_t bpp,
                                std::uint32_t alpha);
s3re::thirdparty::CAnyBmp* __fastcall CAnyBmp_Construct(s3re::thirdparty::CAnyBmp* self, void* edx);
CAnyBmp* __fastcall CAnyBmp_DeletingDestructor(s3re::thirdparty::CAnyBmp* self, void* edx, std::uint32_t flags);
void __fastcall CAnyBmp_Destroy(s3re::thirdparty::CAnyBmp* self, void* edx);
std::uint32_t __fastcall CAnyBmp_GetMemUsed(s3re::thirdparty::CAnyBmp* self, void* edx);
std::uint32_t __fastcall CAnyBmp_GetBytesPerLine(s3re::thirdparty::CAnyBmp* self, void* edx);
void __fastcall CAnyBmp_internalCreate(s3re::thirdparty::CAnyBmp* self, void* edx, std::int32_t width, std::int32_t height,
                                       std::uint32_t bpp, std::uint32_t alpha);
std::uint32_t __fastcall CAnyBmp_initLineArray(s3re::thirdparty::CAnyBmp* self, void* edx);
void __fastcall CAnyBmp_freeMembers(s3re::thirdparty::CAnyBmp* self, void* edx);
CTextException* __fastcall CTextException_DeletingDestructor(s3re::thirdparty::CTextException* self, void* edx, std::uint32_t flags);
void __fastcall CTextException_Destroy(s3re::thirdparty::CTextException* self, void* edx);
CDataSource* __fastcall CDataSource_Construct(s3re::thirdparty::CDataSource* self, void* edx);
CDataSource* __fastcall CDataSource_DeletingDestructor(s3re::thirdparty::CDataSource* self, void* edx, std::uint32_t flags);
void __fastcall CDataSource_Destroy(s3re::thirdparty::CDataSource* self, void* edx);
std::uint8_t* __fastcall CDataSource_Attach(s3re::thirdparty::CDataSource* self, void* edx, const char* name, std::uint8_t* data,
                                            std::uint32_t size);
std::uint32_t __fastcall CDataSource_Close(s3re::thirdparty::CDataSource* self, void* edx);

using ThisFn = decltype(&CPicDecoder_Construct);
S3RE_HOOK(0x005a4980, CPicDecoder_Construct, ThisFn, Original_CPicDecoder_Construct, CPicDecoder_Construct);
S3RE_HOOK(0x005a4990, CPicDecoder_DeletingDestructor, decltype(&CPicDecoder_DeletingDestructor), Original_CPicDecoder_DeletingDestructor,
          CPicDecoder_DeletingDestructor);
S3RE_HOOK(0x005a49d0, CPicDecoder_Destroy, decltype(&CPicDecoder_Destroy), Original_CPicDecoder_Destroy, CPicDecoder_Destroy);
S3RE_HOOK(0x005a4cc0, CPicDecoder_CalcDestBPP, decltype(&CPicDecoder_CalcDestBPP), Original_CPicDecoder_CalcDestBPP,
          CPicDecoder_CalcDestBPP);
S3RE_HOOK(0x005a4ce0, CBmp_Construct, decltype(&CBmp_Construct), Original_CBmp_Construct, CBmp_Construct);
S3RE_HOOK(0x005a4cf0, CBmp_DeletingDestructor, decltype(&CBmp_DeletingDestructor), Original_CBmp_DeletingDestructor, CBmp_DeletingDestructor);
S3RE_HOOK(0x005a4d10, CBmp_Destroy, decltype(&CBmp_Destroy), Original_CBmp_Destroy, CBmp_Destroy);
using CreateFn = decltype(&CBmp_Create);
S3RE_HOOK(0x005a4d20, CBmp_Create, CreateFn, Original_CBmp_Create, CBmp_Create);
S3RE_HOOK(0x005a4d50, CBmp_initLocals, decltype(&CBmp_initLocals), Original_CBmp_initLocals, CBmp_initLocals);
S3RE_HOOK(0x005a4350, CAnyBmp_Construct, decltype(&CAnyBmp_Construct), Original_CAnyBmp_Construct, CAnyBmp_Construct);
S3RE_HOOK(0x005a43c0, CAnyBmp_DeletingDestructor, decltype(&CAnyBmp_DeletingDestructor), Original_CAnyBmp_DeletingDestructor,
          CAnyBmp_DeletingDestructor);
S3RE_HOOK(0x005a43e0, CAnyBmp_Destroy, decltype(&CAnyBmp_Destroy), Original_CAnyBmp_Destroy, CAnyBmp_Destroy);
S3RE_HOOK(0x005a4460, CAnyBmp_GetMemUsed, decltype(&CAnyBmp_GetMemUsed), Original_CAnyBmp_GetMemUsed, CAnyBmp_GetMemUsed);
S3RE_HOOK(0x005a44a0, CAnyBmp_GetBytesPerLine, decltype(&CAnyBmp_GetBytesPerLine), Original_CAnyBmp_GetBytesPerLine, CAnyBmp_GetBytesPerLine);
S3RE_HOOK(0x005a44b0, CAnyBmp_internalCreate, decltype(&CAnyBmp_internalCreate), Original_CAnyBmp_internalCreate, CAnyBmp_internalCreate);
S3RE_HOOK(0x005a4520, CAnyBmp_initLineArray, decltype(&CAnyBmp_initLineArray), Original_CAnyBmp_initLineArray, CAnyBmp_initLineArray);
S3RE_HOOK(0x005a4570, CAnyBmp_freeMembers, decltype(&CAnyBmp_freeMembers), Original_CAnyBmp_freeMembers, CAnyBmp_freeMembers);
S3RE_HOOK(0x005a4290, CTextException_DeletingDestructor, decltype(&CTextException_DeletingDestructor), Original_CTextException_DeletingDestructor,
          CTextException_DeletingDestructor);
S3RE_HOOK(0x005a4330, CTextException_Destroy, decltype(&CTextException_Destroy), Original_CTextException_Destroy, CTextException_Destroy);
S3RE_HOOK(0x005b03f0, CDataSource_Construct, decltype(&CDataSource_Construct), Original_CDataSource_Construct, CDataSource_Construct);
S3RE_HOOK(0x005b0410, CDataSource_DeletingDestructor, decltype(&CDataSource_DeletingDestructor), Original_CDataSource_DeletingDestructor,
          CDataSource_DeletingDestructor);
S3RE_HOOK(0x005b0460, CDataSource_Destroy, decltype(&CDataSource_Destroy), Original_CDataSource_Destroy, CDataSource_Destroy);
S3RE_HOOK(0x005b04a0, CDataSource_Attach, decltype(&CDataSource_Attach), Original_CDataSource_Attach, CDataSource_Attach);
S3RE_HOOK(0x005b0500, CDataSource_Close, decltype(&CDataSource_Close), Original_CDataSource_Close, CDataSource_Close);

// ---------------------------------------------------------------------------
// CPicDecoder
// ---------------------------------------------------------------------------

// Purpose: Constructs the decoder base class (CPNGDecoder's constructor
// runs it).
CPicDecoder::CPicDecoder() {
    S3RE_ORIGINAL_VTABLE(this, kCPicDecoder);
    busy = 0;
}

// The hooked constructor.
CPicDecoder* __fastcall CPicDecoder_Construct(CPicDecoder* self, void* /*edx*/) {
    return ::new (self) CPicDecoder();
}

// Purpose: The decoder's destructor: frees PaintLib's trace file name.
CPicDecoder::~CPicDecoder() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCPicDecoder);
    if (g_paintlibTraceFile != nullptr) {
        GameOperatorDelete(g_paintlibTraceFile);
    }
    g_paintlibTraceFile = nullptr;
}

// The hooked destructor.
void __fastcall CPicDecoder_Destroy(CPicDecoder* self, void* /*edx*/) {
    self->CPicDecoder::~CPicDecoder();
}

// Purpose: Destroys a decoder and frees it if asked to (delete).
CPicDecoder* __fastcall CPicDecoder_DeletingDestructor(s3re::thirdparty::CPicDecoder* self, void* /*edx*/, std::uint32_t flags) {
    self->CPicDecoder::~CPicDecoder();  // inlined in the original
    if ((flags & kDeleteSelf) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

// Purpose: The base decoder decodes nothing (vtable slot 3, the shared NoOp
// 0x59f200 in the original's vtable; CPNGDecoder overrides it).
void CPicDecoder::DoDecode() {}

// Purpose: Picks the output bits per pixel unless the caller asked for one:
// 8 for paletted sources, 32 for the others.
std::int32_t CPicDecoder::CalcDestBPP(std::int32_t srcBpp) {
    if (dest_bpp == 0) {
        dest_bpp = srcBpp > 8 ? 32 : 8;
    }
    return dest_bpp;
}

std::int32_t __fastcall CPicDecoder_CalcDestBPP(s3re::thirdparty::CPicDecoder* self, void* /*edx*/, std::int32_t srcBpp) {
    return self->CalcDestBPP(srcBpp);
}

// ---------------------------------------------------------------------------
// CBmp
// ---------------------------------------------------------------------------

// Purpose: Constructs the bitmap base class (CAnyBmp's constructor runs it).
CBmp::CBmp() {
    S3RE_ORIGINAL_VTABLE(this, kCBmp);
}

// The hooked constructor. CBmp is abstract (C++ can't build one on its
// own): this stores the original's vtable as the constructor does in the
// injected build; no code of ours calls it (CAnyBmp's constructor runs
// CBmp's directly).
CBmp* __fastcall CBmp_Construct(s3re::thirdparty::CBmp* self, void* /*edx*/) {
    S3RE_ORIGINAL_VTABLE(self, kCBmp);
    return self;
}

// Purpose: The bitmap base class's destructor (nothing to free).
CBmp::~CBmp() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCBmp);
}

// The hooked destructor.
void __fastcall CBmp_Destroy(s3re::thirdparty::CBmp* self, void* /*edx*/) {
    self->CBmp::~CBmp();
}

// Purpose: Destroys a bitmap base object and frees it if asked to.
CBmp* __fastcall CBmp_DeletingDestructor(s3re::thirdparty::CBmp* self, void* /*edx*/, std::uint32_t flags) {
    self->CBmp::~CBmp();
    if ((flags & kDeleteSelf) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

// Purpose: (Re)creates the bitmap with a new size and depth: frees the old
// pixels, allocates new ones.
std::uint32_t CBmp::Create(std::int32_t newWidth, std::int32_t newHeight, std::uint32_t newBpp, std::uint32_t newAlpha) {
    FreeMembers();
    return InternalCreate(newWidth, newHeight, newBpp, newAlpha);
}

std::uint32_t __fastcall CBmp_Create(s3re::thirdparty::CBmp* self, void* /*edx*/, std::int32_t width, std::int32_t height,
                                     std::uint32_t bpp, std::uint32_t alpha) {
    return self->CBmp::Create(width, height, bpp, alpha);
}

// Purpose: Stores the bitmap's size and depth, sets up the row pointers and,
// for paletted depths, a grey palette.
void CBmp::InitLocals(std::int32_t newWidth, std::int32_t newHeight, std::uint32_t newBpp, std::uint32_t newAlpha) {
    const std::uint16_t depth = static_cast<std::uint16_t>(newBpp);
    width = newWidth;
    height = newHeight;
    bpp = depth;
    alpha = newAlpha;
    InitLineArray();
    if (depth >= kPalettedLimit) {
        return;
    }
    // bpp is read again: initLineArray could have changed it.
    const std::uint16_t current = bpp;
    const std::int32_t colours = current == 32 ? 0x1000000 : static_cast<std::int32_t>(1u << (current & 31));
    const std::uint8_t step = static_cast<std::uint8_t>(256 / colours);
    for (std::int32_t i = 0; i < colours; ++i) {
        std::uint8_t* entry = palette + (i & 0xff) * 4;  // the palette pointer is re-read per entry
        const std::uint8_t grey = static_cast<std::uint8_t>(static_cast<std::uint8_t>(i) * step);
        entry[2] = grey;
        entry[1] = grey;
        entry[0] = grey;
        entry[3] = 0xff;
    }
}

void __fastcall CBmp_initLocals(s3re::thirdparty::CBmp* self, void* /*edx*/, std::int32_t width, std::int32_t height, std::uint32_t bpp,
                                std::uint32_t alpha) {
    self->InitLocals(width, height, bpp, alpha);
}

// ---------------------------------------------------------------------------
// CAnyBmp
// ---------------------------------------------------------------------------

// Purpose: Constructs an in-memory bitmap: a 16 x 16, 8-bit default.
CAnyBmp::CAnyBmp() {
    S3RE_ORIGINAL_VTABLE(this, kCAnyBmp);
    bits = static_cast<std::uint8_t*>(GameOperatorNew(kDefaultBitsBytes));
    palette = static_cast<std::uint8_t*>(GameOperatorNew(kPaletteBytes));
    S3RE_CALL(kCBmpInitLocals, CBmp_initLocals)(this, nullptr, kDefaultSize, kDefaultSize, kDefaultBpp, 0);
}

// The hooked constructor (the lobby's banner calls it).
s3re::thirdparty::CAnyBmp* __fastcall CAnyBmp_Construct(CAnyBmp* self, void* /*edx*/) {
    return ::new (self) CAnyBmp();
}

// Purpose: Frees an in-memory bitmap's pixels, palette and row pointers.
void CAnyBmp::FreeMembers() {
    GameOperatorDelete(bits);
    bits = nullptr;
    if (palette != nullptr) {
        GameOperatorDelete(palette);
        palette = nullptr;
    }
    GameOperatorDelete(lines);
    lines = nullptr;
}

void __fastcall CAnyBmp_freeMembers(s3re::thirdparty::CAnyBmp* self, void* /*edx*/) {
    self->CAnyBmp::FreeMembers();
}

// Purpose: The in-memory bitmap's destructor.
CAnyBmp::~CAnyBmp() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCAnyBmp);
    CAnyBmp::FreeMembers();  // inlined in the original
}

// The hooked destructor.
void __fastcall CAnyBmp_Destroy(CAnyBmp* self, void* /*edx*/) {
    self->CAnyBmp::~CAnyBmp();
}

// Purpose: Destroys an in-memory bitmap and frees it if asked to.
CAnyBmp* __fastcall CAnyBmp_DeletingDestructor(s3re::thirdparty::CAnyBmp* self, void* /*edx*/, std::uint32_t flags) {
    self->CAnyBmp::~CAnyBmp();
    if ((flags & kDeleteSelf) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

// Purpose: How many bytes the bitmap uses (pixels, palette, headers).
std::uint32_t CAnyBmp::GetMemUsed() {
    std::uint32_t extra = kHeaderBytes;
    if (bpp < kPalettedLimit) {
        extra = (1u << (bpp & 31)) * 4 + kHeaderBytes;
    }
    const std::uint32_t pixels = (static_cast<std::uint32_t>(bpp) >> 3) * static_cast<std::uint32_t>(width) *
                                 static_cast<std::uint32_t>(height);
    return pixels + extra + kHeaderBytes;
}

std::uint32_t __fastcall CAnyBmp_GetMemUsed(s3re::thirdparty::CAnyBmp* self, void* /*edx*/) {
    return self->CAnyBmp::GetMemUsed();
}

// Purpose: The bytes of one pixel row.
std::uint32_t CAnyBmp::GetBytesPerLine() {
    return (static_cast<std::uint32_t>(bpp) >> 3) * static_cast<std::uint32_t>(width);
}

std::uint32_t __fastcall CAnyBmp_GetBytesPerLine(s3re::thirdparty::CAnyBmp* self, void* /*edx*/) {
    return self->CAnyBmp::GetBytesPerLine();
}

// Purpose: Allocates the pixels (and the palette for 8 bits) of a new size.
// Returns 0 (the original returns nothing: EAX is what initLocals left,
// and CBmp::Create's callers ignore it).
std::uint32_t CAnyBmp::InternalCreate(std::int32_t newWidth, std::int32_t newHeight, std::uint32_t newBpp,
                                      std::uint32_t newAlpha) {
    const std::uint16_t depth = static_cast<std::uint16_t>(newBpp);
    bits = static_cast<std::uint8_t*>(GameOperatorNew(
        (static_cast<std::uint32_t>(depth) >> 3) * static_cast<std::uint32_t>(newWidth) * static_cast<std::uint32_t>(newHeight)));
    palette = depth == 8 ? static_cast<std::uint8_t*>(GameOperatorNew(kPaletteBytes)) : nullptr;
    S3RE_CALL(kCBmpInitLocals, CBmp_initLocals)(this, nullptr, newWidth, newHeight, newBpp, newAlpha);
    return 0;
}

void __fastcall CAnyBmp_internalCreate(s3re::thirdparty::CAnyBmp* self, void* /*edx*/, std::int32_t width, std::int32_t height,
                                       std::uint32_t bpp, std::uint32_t alpha) {
    self->CAnyBmp::InternalCreate(width, height, bpp, alpha);
}

// Purpose: Builds the array of row pointers into the pixels.
std::uint32_t CAnyBmp::InitLineArray() {
    lines = static_cast<std::uint8_t**>(GameOperatorNew(static_cast<std::uint32_t>(height) * sizeof(*lines)));
    const std::uint32_t bytesPerLine = GetBytesPerLine();
    std::uint32_t offset = 0;
    for (std::int32_t row = 0; row < height; ++row) {  // height, bits and lines re-read per row
        lines[row] = bits + offset;
        offset += bytesPerLine;
    }
    return bytesPerLine;
}

std::uint32_t __fastcall CAnyBmp_initLineArray(s3re::thirdparty::CAnyBmp* self, void* /*edx*/) {
    return self->CAnyBmp::InitLineArray();
}

// ---------------------------------------------------------------------------
// CTextException
// ---------------------------------------------------------------------------

// Purpose: The PaintLib exception's destructor: frees its text.
CTextException::~CTextException() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCTextException);
    GameOperatorDelete(text);
}

// The hooked destructor (the thrown object's, through the throw info).
void __fastcall CTextException_Destroy(CTextException* exception, void* /*edx*/) {
    exception->CTextException::~CTextException();
}

// Purpose: Destroys a PaintLib exception and frees it if asked to.
CTextException* __fastcall CTextException_DeletingDestructor(s3re::thirdparty::CTextException* self, void* /*edx*/, std::uint32_t flags) {
    self->CTextException::~CTextException();  // inlined in the original
    if ((flags & kDeleteSelf) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

// ---------------------------------------------------------------------------
// CDataSource
// ---------------------------------------------------------------------------

// Purpose: Constructs the decoder's input source (base of CFileSource).
CDataSource::CDataSource() {
    S3RE_ORIGINAL_VTABLE(this, kCDataSource);
    name = nullptr;
    data = nullptr;
    cursor = nullptr;
}

// The hooked constructor (also called by the original's CFileSource
// constructor in the injected build).
CDataSource* __fastcall CDataSource_Construct(s3re::thirdparty::CDataSource* self, void* /*edx*/) {
    return ::new (self) CDataSource();
}

// Purpose: The input source's destructor: forgets the attached data.
CDataSource::~CDataSource() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCDataSource);
    if (data == nullptr) {
        return;
    }
    GameOperatorDelete(name);
    name = nullptr;
    data = nullptr;
    cursor = nullptr;
}

// The hooked destructor.
void __fastcall CDataSource_Destroy(CDataSource* source, void* /*edx*/) {
    source->CDataSource::~CDataSource();
}

// Purpose: Destroys an input source and frees it if asked to (vtable slot
// 0; the compiler's own deleting destructor does the same with
// S3RE_GAME_HEAP_OPERATORS).
CDataSource* __fastcall CDataSource_DeletingDestructor(s3re::thirdparty::CDataSource* self, void* /*edx*/, std::uint32_t flags) {
    self->CDataSource::~CDataSource();  // inlined in the original
    if ((flags & kDeleteSelf) != 0) {
        GameOperatorDelete(self);
    }
    return self;
}

// Purpose: Attaches a block of file data (the mapped file) under its name.
std::uint8_t* CDataSource::Attach(const char* sourceName, std::uint8_t* sourceData, std::uint32_t sourceSize) {
    name = CopyString(sourceName);
    cursor = sourceData;
    data = sourceData;
    size = sourceSize;
    return sourceData;
}

std::uint8_t* __fastcall CDataSource_Attach(s3re::thirdparty::CDataSource* self, void* /*edx*/, const char* name, std::uint8_t* data,
                                            std::uint32_t size) {
    return self->CDataSource::Attach(name, data, size);
}

// Purpose: Detaches the data (CFileSource::Close calls it).
std::uint32_t CDataSource::Close() {
    GameOperatorDelete(name);
    name = nullptr;
    data = nullptr;
    cursor = nullptr;
    return 0;
}

std::uint32_t __fastcall CDataSource_Close(s3re::thirdparty::CDataSource* self, void* /*edx*/) {
    return self->CDataSource::Close();
}

}  // namespace s3re::thirdparty

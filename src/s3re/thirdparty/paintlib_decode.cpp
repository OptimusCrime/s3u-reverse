// PaintLib's PNG decode and its file entry point (re/picture_code.md;
// thiscall, written as __fastcall with the dummy EDX):
//
//   0x005a4680 CPNGDecoder::DoDecode() (vtable slot 3, called by
//              CPicDecoder::MakeBmp 0x5a4ba0): png_create_read_struct("1.0.2",
//              null, PaintLib's error callback 0x5a4970 (throws a
//              CTextException), NoOp 0x59f200 as warning callback);
//              png_create_info_struct; png_set_read_fn(png, the data source
//              (+4), PaintLib's read callback 0x5a4610); png_read_info;
//              png_get_IHDR(width, height, bit depth, colour type, interlace).
//              Per colour type (CalcDestBPP 0x5a4cc0 picks the destination
//              depth +0x10 unless the caller asked for one):
//                RGBA: 32 bits, alpha; RGB: 32 bits;
//                grey: 8 bits, or for 32: png_set_gray_to_rgb, png_set_expand;
//                grey + alpha: 32 bits, gray_to_rgb, expand, alpha;
//                palette: 8 bits, or (16-bit depth or 32 asked for)
//                png_set_expand and 32 bits;
//                anything else: "alpha" is the interlace type (a register
//                the original reused; only its zero-ness counts).
//              At 32 bits: png_set_bgr, and without alpha
//              png_set_filler(0xff, after). The bitmap's Create (vtable slot
//              1: width, height, the depth as a 16-bit word, alpha 0/1).
//              Grey at 8 bits: a grey ramp of 2^depth entries
//              (i * 255 / (2^depth - 1), signed) into the bitmap's palette
//              (+0x10, re-read per entry; entry index the counter's low
//              byte). Not at 32 bits: png_get_PLTE's entries into the
//              palette (red, green, blue -> +2, +1, +0, alpha 0xff).
//              16-bit depth: png_set_strip_16; below 8 (signed):
//              png_set_packing. png_read_image into the bitmap's line array
//              (+0x1c), png_read_end, png_destroy_read_struct(&png, &info,
//              null).
//              catch (CTextException) (by value, no object; funcinfo
//              0x680e98): png_destroy_read_struct(&png, &info, null) and
//              rethrow.
//   0x005a4a00 CPicDecoder::MakeBmpFromFile(file name, CBmp*, bpp wanted)
//              (vtable slot 1, ret 0xc; the lobby's banner): sprintf "---
//              Decoding file %s. ---\n" and append it to PaintLib's trace
//              file at trace level >= 1 (fopen "a+t", fprintf with the text
//              as the format, fclose); new CFileSource (0x20 bytes, constructor
//              0x5a9b90; the block is deleted if the constructor throws);
//              Open (slot 3) with the name; an error code: "Opening %s
//              failed" wrapped as "Decoder error: %s\n" (traced at level
//              >= 0) thrown as CTextException(code, text) by value (throw
//              info 0x680e88). Else this->MakeBmp (slot 2: source, bitmap,
//              bpp), source->Close (slot 2), delete the source (deleting
//              destructor, slot 0, 1).
//              catch (CTextException) (funcinfo 0x680ef0): delete the
//              source (if constructed) and rethrow.
//
// Both catch only PaintLib's CTextException (other exceptions pass
// through without the cleanup). The catch blocks are __finally blocks
// here, run when the exception unwinds the function: the cleanup happens
// at the same point (after the frames inside the try block are unwound,
// before the frames outside), and the exception goes on unchanged. (A
// __except that saves and rethrows the exception would not do: when an
// __except of our DLL handles a C++ exception, its runtime destroys the
// thrown object, and the CTextException thrown by value would lose its
// text.) A filter that never handles notes that a CTextException (matched
// like the original's catch clause; not another exception, nor a longjmp's
// unwinding) is on its way. Differs only in when the outer handler is
// searched for (docs/todo/known-differences.md), e.g. for an exception
// nobody catches: the original would run the cleanup before the crash.
// Known difference: an exception from png_create_read_struct or
// png_create_info_struct reaches the original's catch with the png / info
// locals not yet set (stack garbage passed to png_destroy_read_struct);
// ours are null. Only out-of-memory gets there (PaintLib's own version
// string matches).
// EAX is not used by the callers.

#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "thirdparty/png_calls.h"
#include "thirdparty/png_struct.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <excpt.h>
#include <memory>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
void __cdecl Crt_sprintf();                                                 // msvc6/crt_format.cpp, a naked function
Msvc6File* __cdecl HostCrt_Fopen(const char* name, const char* mode);       // msvc6/host_crt_stdio.cpp
std::int32_t __cdecl HostCrt_Fclose(Msvc6File* file);                       // msvc6/host_crt_stdio.cpp
}  // namespace s3re::msvc6

namespace s3re::thirdparty {

// Our replacements called here (S3RE_CALL, game/call.h).
void* __fastcall CFileSource_Construct(void* self, void*);                                          // paintlib2.cpp
std::int32_t __fastcall CPicDecoder_CalcDestBPP(void* self, void*, std::int32_t srcBpp);            // paintlib.cpp
void* __fastcall CTextException_Construct(void* self, void*, std::int32_t code, const char* text);  // paintlib2.cpp
PngStruct* __cdecl png_create_read_struct(const char* version, void* errorPtr, void* errorFn,
                                          void* warnFn);  // png_create_read.cpp

namespace {

using game::g_paintlibTraceFile;
using game::g_paintlibTraceLevel;

#pragma pack(push, 1)
}  // namespace

// CPicDecoder / CPNGDecoder's fields (paintlib.cpp, paintlib_make_bmp.cpp).
struct PicDecoder {
    const std::uintptr_t* vtable;  // 0x00
    void* source;                  // 0x04 the CDataSource
    void* bitmap;                  // 0x08 the CBmp
    void* palette;                 // 0x0c
    std::int32_t destBpp;          // 0x10
    std::int32_t busy;             // 0x14
};

namespace {
// CBmp's fields DoDecode reads (paintlib.cpp).
struct Bitmap {
    const std::uintptr_t* vtable;  // 0x00
    std::uint32_t width;           // 0x04
    std::uint32_t height;          // 0x08
    std::uint32_t bpp;             // 0x0c (16 bits used)
    std::uint8_t* palette;         // 0x10 256 entries of blue, green, red, alpha
    void* bits;                    // 0x14
    std::int32_t alpha;            // 0x18
    std::uint8_t** lines;          // 0x1c
};
// A CDataSource / CFileSource as MakeBmpFromFile sees it: its vtable.
struct DataSource {
    const std::uintptr_t* vtable;  // 0x00
};
struct TextExceptionObject {
    std::uint32_t vtable;
    std::int32_t code;
    char* text;
};
#pragma pack(pop)
static_assert(offsetof(PicDecoder, destBpp) == 0x10);
static_assert(offsetof(Bitmap, palette) == 0x10);
static_assert(offsetof(Bitmap, lines) == 0x1c);
static_assert(sizeof(TextExceptionObject) == 12);

// libpng's colour types (png.h 1.0.2).
constexpr std::int32_t kColorGray = 0;
constexpr std::int32_t kColorRgb = 2;
constexpr std::int32_t kColorPalette = 3;
constexpr std::int32_t kColorGrayAlpha = 4;
constexpr std::int32_t kColorRgba = 6;

constexpr std::int32_t kTrueColorBpp = 32;
constexpr std::int32_t kPaletteBpp = 8;
constexpr std::int32_t kSixteenBitDepth = 16;
constexpr std::int32_t kByteDepth = 8;
constexpr std::uint32_t kFillerOpaque = 0xff;
constexpr std::int32_t kFillerAfter = 1;   // PNG_FILLER_AFTER
constexpr std::uint8_t kOpaque = 0xff;
constexpr std::uint32_t kPaletteEntryMask = 0xff;
constexpr std::int32_t kMaxGrey = 255;

constexpr std::size_t kBitmapCreateSlot = 1;
constexpr std::size_t kSourceDeleteSlot = 0;
constexpr std::size_t kSourceCloseSlot = 2;
constexpr std::size_t kSourceOpenSlot = 3;
constexpr std::size_t kDecoderMakeBmpSlot = 2;
constexpr std::uint32_t kFileSourceBytes = 0x20;
constexpr std::int32_t kDecodingTraceLevel = 1;  // "--- Decoding file" is traced from level 1
constexpr std::int32_t kErrorTraceLevel = 0;
constexpr std::size_t kMessageBytes = 256;

// libpng and PaintLib functions DoDecode calls (cdecl unless noted).
S3RE_CODE_CONSTANT std::uintptr_t kPngCreateReadStruct = S3RE_CODE(0x005a5030, png_create_read_struct);
S3RE_CODE_CONSTANT std::uintptr_t kPngCreateInfoStruct = S3RE_CODE(0x005a4f30, png_create_info_struct);
S3RE_CODE_CONSTANT std::uintptr_t kPngReadInfo = S3RE_CODE(0x005a5180, png_read_info);
S3RE_CODE_CONSTANT std::uintptr_t kPngGetIhdr = S3RE_CODE(0x005a9990, png_get_IHDR);
S3RE_CODE_CONSTANT std::uintptr_t kPngGetPlte = S3RE_CODE(0x005a9a80, png_get_PLTE);
S3RE_CODE_CONSTANT std::uintptr_t kPngSetGrayToRgb = S3RE_CODE(0x005a6210, png_set_gray_to_rgb);
S3RE_CODE_CONSTANT std::uintptr_t kPngSetExpand = S3RE_CODE(0x005a6200, png_set_expand);
S3RE_CODE_CONSTANT std::uintptr_t kPngSetBgr = S3RE_CODE(0x005a5dc0, png_set_bgr);
S3RE_CODE_CONSTANT std::uintptr_t kPngSetFiller = S3RE_CODE(0x005a5e20, png_set_filler);
S3RE_CODE_CONSTANT std::uintptr_t kPngSetStrip16 = S3RE_CODE(0x005a61f0, png_set_strip_16);
S3RE_CODE_CONSTANT std::uintptr_t kPngSetPacking = S3RE_CODE(0x005a5dd0, png_set_packing);
S3RE_CODE_CONSTANT std::uintptr_t kPngReadImage = S3RE_CODE(0x005a5890, png_read_image);
S3RE_CODE_CONSTANT std::uintptr_t kPngReadEnd = S3RE_CODE(0x005a58f0, png_read_end);
S3RE_CODE_CONSTANT std::uintptr_t kPngDestroyReadStruct = S3RE_CODE(0x005a5b00, png_destroy_read_struct);
S3RE_CODE_CONSTANT std::uintptr_t kPaintlibPngError = S3RE_CODE(0x005a4970, CPNGDecoder_PngError);   // PaintLib's error callback (throws)
S3RE_CODE_CONSTANT std::uintptr_t kPaintlibPngWarning = S3RE_CODE(0x0059f200, NoOp);  // a NoOp
S3RE_CODE_CONSTANT std::uintptr_t kPaintlibPngRead = S3RE_CODE(0x005a4610, CPNGDecoder_ReadData);     // PaintLib's read callback
constexpr std::uintptr_t kCalcDestBpp = 0x005a4cc0;         // CPicDecoder::CalcDestBPP (thiscall)
S3RE_CODE_CONSTANT std::uintptr_t kCFileSourceConstruct = S3RE_CODE(0x005a9b90, CFileSource_Construct);  // thiscall
S3RE_CODE_CONSTANT std::uintptr_t kCTextExceptionConstruct = S3RE_CODE(0x005a4230, CTextException_Construct);  // thiscall (code, text)
S3RE_CODE_CONSTANT std::uintptr_t kCxxThrowException = S3RE_CODE(0x0061f027, Crt_CxxThrowException);
constexpr std::uintptr_t kSprintf = 0x0061f27e;
constexpr std::uintptr_t kFopen = 0x00621543;
constexpr std::uintptr_t kFclose = 0x00621459;

using BitmapCreateFn = void(__fastcall*)(Bitmap* self, void* edx, std::uint32_t width, std::uint32_t height,
                                         std::uint16_t bpp, std::int32_t alpha);
using SourceOpenFn = std::int32_t(__fastcall*)(DataSource* self, void* edx, const char* name);
using SourceVoidFn = void(__fastcall*)(DataSource* self, void* edx);
using SourceDeleteFn = void*(__fastcall*)(DataSource* self, void* edx, std::uint32_t flags);
using DecoderMakeBmpFn = void(__fastcall*)(PicDecoder* self, void* edx, DataSource* source, void* bitmap,
                                           std::int32_t bppWanted);
using ExceptionConstructFn = void*(__fastcall*)(void* self, void* edx, std::int32_t code, const char* text);
using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);
using SprintfFn = int(__cdecl*)(char* buffer, const char* format, ...);
using FopenFn = void*(__cdecl*)(const char* name, const char* mode);
using FcloseFn = int(__cdecl*)(void* file);

template <typename Fn>
Fn CallAt(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}

// The filter standing for the catch (CTextException) blocks: notes a
// CTextException (the clause's type descriptor 0x69a4b0), handles nothing.
constexpr char kTextExceptionName[] = ".?AVCTextException@@";
int NoteTextException(const EXCEPTION_POINTERS* pointers, bool* seen) {
    if (msvc6::MatchPointerCatch(pointers->ExceptionRecord, game::type_descriptor::kCTextException, kTextExceptionName)
            .matched) {
        *seen = true;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

// --- DoDecode ------------------------------------------------------------------

void CalcDestBpp(PicDecoder* self, std::int32_t srcBpp) {
    S3RE_CALL(kCalcDestBpp, CPicDecoder_CalcDestBPP)(self, nullptr, srcBpp);
}

// The grey ramp of an 8-bit grey image (0x5a4811..0x5a484d).
void FillGreyPalette(PicDecoder* self, std::int32_t bitDepth) {
    const std::int32_t entries = static_cast<std::int32_t>(1u << (bitDepth & 31));
    for (std::int32_t i = 0; i < entries; ++i) {
        const std::int32_t grey = static_cast<std::int32_t>(static_cast<std::uint32_t>(i) * kMaxGrey) / (entries - 1);
        std::uint8_t* const entry =
            static_cast<Bitmap*>(self->bitmap)->palette + (static_cast<std::uint32_t>(i) & kPaletteEntryMask) * 4;
        entry[3] = kOpaque;
        entry[2] = static_cast<std::uint8_t>(grey);
        entry[1] = static_cast<std::uint8_t>(grey);
        entry[0] = static_cast<std::uint8_t>(grey);
    }
}

// The PNG's palette into the bitmap's (0x5a4862..0x5a48c5).
void CopyPalette(PicDecoder* self, PngStruct* png, PngInfo* info) {
    PngColor* palette = nullptr;
    std::int32_t count = 0;
    S3RE_CALL(kPngGetPlte, png_get_PLTE)(png, info, reinterpret_cast<void**>(&palette), &count);
    for (std::int32_t i = 0; i < count; ++i) {
        const PngColor color = palette[i];
        std::uint8_t* const entry =
            static_cast<Bitmap*>(self->bitmap)->palette + (static_cast<std::uint32_t>(i) & kPaletteEntryMask) * 4;
        entry[2] = color.red;
        entry[1] = color.green;
        entry[0] = color.blue;
        entry[3] = kOpaque;
    }
}

// The try block of DoDecode (0x5a46a3..0x5a4919); png and info are the
// function's locals, which the catch block reads.
void DecodePng(PicDecoder* self, PngStruct** png, PngInfo** info) {
    *png = S3RE_CALL(kPngCreateReadStruct, png_create_read_struct)(game::texts::kPaintlibPngVersion, nullptr,
                                                                   reinterpret_cast<void*>(kPaintlibPngError),
                                                                   reinterpret_cast<void*>(kPaintlibPngWarning));
    *info = S3RE_CALL(kPngCreateInfoStruct, png_create_info_struct)(*png);
    S3RE_CALL(calls::kPngSetReadFn, png_set_read_fn)(*png, self->source, reinterpret_cast<void*>(kPaintlibPngRead));
    S3RE_CALL(kPngReadInfo, png_read_info)(*png, *info);
    std::uint32_t width;
    std::uint32_t height;
    std::int32_t bitDepth;
    std::int32_t colorType;
    std::int32_t interlace;
    S3RE_CALL(kPngGetIhdr, png_get_IHDR)(*png, *info, &width, &height, &bitDepth, &colorType, &interlace, nullptr,
                                         nullptr);

    bool alpha = false;
    switch (colorType) {
        case kColorRgba:
            CalcDestBpp(self, kTrueColorBpp);
            alpha = true;
            break;
        case kColorGray:
            if (self->destBpp != kTrueColorBpp) {
                CalcDestBpp(self, kPaletteBpp);
            } else {
                CalcDestBpp(self, kTrueColorBpp);
                S3RE_CALL(kPngSetGrayToRgb, png_set_gray_to_rgb)(*png);
                S3RE_CALL(kPngSetExpand, png_set_expand)(*png);
            }
            break;
        case kColorGrayAlpha:
            CalcDestBpp(self, kTrueColorBpp);
            S3RE_CALL(kPngSetGrayToRgb, png_set_gray_to_rgb)(*png);
            S3RE_CALL(kPngSetExpand, png_set_expand)(*png);
            alpha = true;
            break;
        case kColorPalette:
            if (bitDepth != kSixteenBitDepth && self->destBpp != kTrueColorBpp) {
                CalcDestBpp(self, kPaletteBpp);
            } else {
                S3RE_CALL(kPngSetExpand, png_set_expand)(*png);
                CalcDestBpp(self, kTrueColorBpp);
            }
            break;
        case kColorRgb:
            CalcDestBpp(self, kTrueColorBpp);
            break;
        default:
            alpha = interlace != 0;  // the original's register held the interlace type here
            break;
    }

    if (self->destBpp == kTrueColorBpp) {
        S3RE_CALL(kPngSetBgr, png_set_bgr)(*png);
        if (!alpha) {
            S3RE_CALL(kPngSetFiller, png_set_filler)(*png, kFillerOpaque, kFillerAfter);
        }
    }
    Bitmap* const bitmap = static_cast<Bitmap*>(self->bitmap);
    reinterpret_cast<BitmapCreateFn>(bitmap->vtable[kBitmapCreateSlot])(
        bitmap, nullptr, width, height, static_cast<std::uint16_t>(self->destBpp), alpha ? 1 : 0);

    if (colorType == kColorGray && self->destBpp != kTrueColorBpp) {
        FillGreyPalette(self, bitDepth);
    }
    if (self->destBpp != kTrueColorBpp) {
        CopyPalette(self, *png, *info);
    }
    if (bitDepth == kSixteenBitDepth) {
        S3RE_CALL(kPngSetStrip16, png_set_strip_16)(*png);
    }
    if (bitDepth < kByteDepth) {
        S3RE_CALL(kPngSetPacking, png_set_packing)(*png);
    }
    S3RE_CALL(kPngReadImage, png_read_image)(*png, static_cast<Bitmap*>(self->bitmap)->lines);
    S3RE_CALL(kPngReadEnd, png_read_end)(*png, *info);
    S3RE_CALL(kPngDestroyReadStruct, png_destroy_read_struct)(png, info, nullptr);
}

// --- MakeBmpFromFile -------------------------------------------------------------

// Appends the text to PaintLib's trace file at trace level `minimum` and up.
void Trace(const char* text, std::int32_t minimum) {
    if (g_paintlibTraceLevel < minimum || g_paintlibTraceFile == nullptr) {
        return;
    }
    void* const file =
        S3RE_CALL_AS(kFopen, msvc6::HostCrt_Fopen, FopenFn)(g_paintlibTraceFile, game::texts::kPaintlibTraceMode);
    if (file == nullptr) {
        return;
    }
    // The text as the format, as in the original.
    S3RE_CALL_AS(calls::kFprintf, msvc6::HostCrt_Fprintf, calls::FprintfFn)(file, text);
    S3RE_CALL_AS(kFclose, msvc6::HostCrt_Fclose, FcloseFn)(file);
}

// new CFileSource (0x5a4a81..0x5a4aa4): the block is deleted when the
// constructor throws (the original's EH state 1); null without memory.
DataSource* NewFileSource() {
    void* const block = msvc6::GameOperatorNew(kFileSourceBytes);
    if (block == nullptr) {
        return nullptr;
    }
    DataSource* source = nullptr;
    __try {
        source = static_cast<DataSource*>(S3RE_CALL(kCFileSourceConstruct, CFileSource_Construct)(block, nullptr));
    } __finally {
        if (_abnormal_termination()) {
            msvc6::GameOperatorDelete(block);
        }
    }
    return source;
}

// "Opening %s failed" (0x5a4abe..0x5a4b43): traced, then thrown.
[[noreturn]] void ThrowOpeningFailed(std::int32_t code, const char* fileName) {
    char opening[kMessageBytes];
    char text[kMessageBytes];
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, SprintfFn)(opening, game::texts::kPaintlibOpeningFailed, fileName);
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, SprintfFn)(text, game::texts::kPaintlibDecoderError, opening);
    Trace(text, kErrorTraceLevel);
    TextExceptionObject exception;
    S3RE_CALL(kCTextExceptionConstruct, CTextException_Construct)(&exception, nullptr, code, text);
    S3RE_CALL(kCxxThrowException, msvc6::Crt_CxxThrowException)(
        &exception, reinterpret_cast<const void*>(game::throw_info::kCTextException));
    __assume(0);
}

// The try block of MakeBmpFromFile (0x5a4a81..0x5a4b5d); `source` is the
// function's local, which the catch block reads.
void DecodeFile(PicDecoder* self, const char* fileName, void* bitmap, std::int32_t bppWanted, DataSource** source) {
    DataSource* const created = NewFileSource();
    *source = created;
    const std::int32_t error =
        reinterpret_cast<SourceOpenFn>(created->vtable[kSourceOpenSlot])(created, nullptr, fileName);
    if (error != 0) {
        ThrowOpeningFailed(error, fileName);
    }
    reinterpret_cast<DecoderMakeBmpFn>(self->vtable[kDecoderMakeBmpSlot])(self, nullptr, created, bitmap, bppWanted);
    reinterpret_cast<SourceVoidFn>(created->vtable[kSourceCloseSlot])(created, nullptr);
}

void DeleteSource(DataSource* source) {
    if (source != nullptr) {
        reinterpret_cast<SourceDeleteFn>(source->vtable[kSourceDeleteSlot])(source, nullptr, 1);
    }
}

}  // namespace

using DoDecodeFn = void(__fastcall*)(PicDecoder* self, void* edx);
using MakeBmpFromFileFn = void(__fastcall*)(PicDecoder* self, void* edx, const char* fileName, void* bitmap,
                                            std::int32_t bppWanted);

void __fastcall CPNGDecoder_DoDecode(PicDecoder* self, void* edx);
void __fastcall CPicDecoder_MakeBmpFromFile(PicDecoder* self, void* edx, const char* fileName, void* bitmap,
                                            std::int32_t bppWanted);

S3RE_HOOK(0x005a4680, CPNGDecoder_DoDecode, DoDecodeFn, Original_CPNGDecoder_DoDecode, CPNGDecoder_DoDecode);
S3RE_HOOK(0x005a4a00, CPicDecoder_MakeBmpFromFile, MakeBmpFromFileFn, Original_CPicDecoder_MakeBmpFromFile,
          CPicDecoder_MakeBmpFromFile);

// Purpose: Decodes a PNG (the online lobby's banner) with libpng into the
// decoder's bitmap, choosing 8 bits with a palette or 32-bit BGRA.
void __fastcall CPNGDecoder_DoDecode(PicDecoder* self, void* /*edx*/) {
    PngStruct* png = nullptr;
    PngInfo* info = nullptr;
    bool exception = false;
    __try {
        __try {
            DecodePng(self, &png, &info);
        } __except (NoteTextException(GetExceptionInformation(), &exception)) {
        }
    } __finally {
        if (_abnormal_termination() && exception) {  // the catch block 0x5a4932
            S3RE_CALL(kPngDestroyReadStruct, png_destroy_read_struct)(&png, &info, nullptr);
        }
    }
}

// Purpose: Loads a picture file (the lobby's banner, Banner\Banner.png)
// into a bitmap: opens it as a PaintLib file source and decodes it.
void __fastcall CPicDecoder_MakeBmpFromFile(PicDecoder* self, void* /*edx*/, const char* fileName, void* bitmap,
                                            std::int32_t bppWanted) {
    char message[kMessageBytes];
    S3RE_CALL_AS(kSprintf, msvc6::Crt_sprintf, SprintfFn)(message, game::texts::kPaintlibDecodingFile, fileName);
    Trace(message, kDecodingTraceLevel);
    DataSource* source = nullptr;
    bool exception = false;
    __try {
        __try {
            DecodeFile(self, fileName, bitmap, bppWanted, &source);
        } __except (NoteTextException(GetExceptionInformation(), &exception)) {
        }
    } __finally {
        if (_abnormal_termination() && exception) {  // the catch block 0x5a4b86
            DeleteSource(source);
        }
    }
    DeleteSource(source);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests. Both functions run once as the original and once as ours, on the
// same inputs, with their callees replaced by recording stubs (a jump over
// the callee's first bytes for the duration of the run) that return or
// write values chosen by the case, and that throw a game C++ exception at
// a chosen call (a CTextException, which the catch blocks take, or an int,
// which they let pass; from a frame that logs its unwinding). The
// exception is read in an SEH filter and caught further out by a C++
// catch (...), like the game's caller.
// Compared: the call log (pointers to the functions' own locals left out,
// others as values or relations), the objects (decoder, bitmap, palettes
// with guard bytes), and the exception that came out (code, throw info,
// the int or CTextException's vtable, code and text). MakeBmpFromFile also
// compares PaintLib's trace file.

namespace {

constexpr DWORD kCxxExceptionCode = 0xe06d7363;
constexpr std::size_t kMaxCalls = 48;
constexpr std::size_t kPaletteBytes = 1024 + 16;  // 256 entries and guard bytes

struct CallRecord {
    std::uint32_t id;
    std::uint32_t values[5];
};

struct Outcome {
    bool raised;
    std::uint32_t code;
    std::uint32_t throwInfo;
    std::int32_t thrownInt;
    std::uint32_t exceptionVtable;
    std::int32_t exceptionCode;
    char exceptionText[kMessageBytes];
};

// What one run records.
struct Log {
    CallRecord calls[kMaxCalls];
    std::uint32_t count;
    std::uint32_t throwAt;  // throw at this call (1-based; 0: never)
    bool throwText;         // a CTextException (else an int)
};

Log* g_log = nullptr;
std::int32_t g_thrownInt = 0;

// Calls that may throw: all of DoDecode's; of MakeBmpFromFile's, the ones
// inside its try block (not the deletes, which also run in the cleanup).
bool MayThrow(std::uint32_t id);

void ThrowUnwinding(std::uint32_t id);

// Records a call; throws when it is the chosen one.
void Record(std::uint32_t id, std::uint32_t a = 0, std::uint32_t b = 0, std::uint32_t c = 0, std::uint32_t d = 0,
            std::uint32_t e = 0) {
    Log* const log = g_log;
    if (log->count < kMaxCalls) {
        log->calls[log->count] = CallRecord{id, {a, b, c, d, e}};
    }
    if (++log->count == log->throwAt && MayThrow(id)) {
        ThrowUnwinding(id);
    }
}

// Throws from a frame that logs its own unwinding (test/unwind_marker.h's
// idea): the log then shows whether the cleanup ran after the frames
// inside the try block were unwound, as in the original.
constexpr std::uint32_t kUnwound = 0xDEAD;
TextExceptionObject g_thrownText;
void ThrowUnwinding(std::uint32_t id) {
    __try {
        if (g_log->throwText) {
            CallAt<ExceptionConstructFn>(kCTextExceptionConstruct)(&g_thrownText, nullptr, static_cast<std::int32_t>(id),
                                                              "stub");
            CallAt<ThrowFn>(kCxxThrowException)(&g_thrownText,
                                            reinterpret_cast<const void*>(game::throw_info::kCTextException));
        }
        g_thrownInt = static_cast<std::int32_t>(0x1000 + id);
        CallAt<ThrowFn>(kCxxThrowException)(&g_thrownInt, reinterpret_cast<const void*>(game::throw_info::kInt));
    } __finally {
        if (AbnormalTermination()) {
            Record(kUnwound, id);
        }
    }
}

std::uint32_t U(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

// Records the exception in the search pass and lets a C++ catch (...)
// further out handle it, as the game's caller (CLobbyDialog::LoadBanner's
// catch) does: the thrown object is then destroyed after the catch block,
// not when an __except handles it (which would put the CTextException's
// text delete before the unwinding).
int CaptureOutcome(const EXCEPTION_POINTERS* pointers, Outcome* out) {
    const EXCEPTION_RECORD* const record = pointers->ExceptionRecord;
    out->raised = true;
    out->code = record->ExceptionCode;
    if (record->ExceptionCode == kCxxExceptionCode && record->NumberParameters >= 3) {
        out->throwInfo = static_cast<std::uint32_t>(record->ExceptionInformation[2]);
        const void* const object = reinterpret_cast<const void*>(record->ExceptionInformation[1]);
        if (out->throwInfo == game::throw_info::kInt) {
            out->thrownInt = *static_cast<const std::int32_t*>(object);
        } else if (out->throwInfo == game::throw_info::kCTextException) {
            const auto* const exception = static_cast<const TextExceptionObject*>(object);
            out->exceptionVtable = exception->vtable;
            out->exceptionCode = exception->code;
            if (exception->text != nullptr) {
                std::strncpy(out->exceptionText, exception->text, kMessageBytes - 1);
            }
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

void DumpLogs(test::Context& ctx, const Log& a, const Log& b) {
    for (std::uint32_t k = 0; k < kMaxCalls && (k < a.count || k < b.count); ++k) {
        const CallRecord& x = a.calls[k];
        const CallRecord& y = b.calls[k];
        ctx.Fail(__FILE__, __LINE__, "    %2u: %4x %08x %08x %08x | %4x %08x %08x %08x", k, x.id, x.values[0], x.values[1],
                 x.values[2], y.id, y.values[0], y.values[1], y.values[2]);
    }
}

// --- DoDecode's case ---------------------------------------------------------------

struct DecodeCase {
    std::uint32_t width;
    std::uint32_t height;
    std::int32_t bitDepth;
    std::int32_t colorType;
    std::int32_t interlace;
    bool plteWrites;
    std::int32_t plteCount;
    bool createSwapsPalette;  // the bitmap's Create points its palette at the second buffer
};

struct DecodeWorld {
    PicDecoder decoder;
    Bitmap bitmap;
    std::uint8_t palettes[2][kPaletteBytes];
    std::uint8_t lines[16];
};

const DecodeCase* g_case = nullptr;
DecodeWorld* g_world = nullptr;
std::uint8_t g_fakePng[sizeof(PngStruct)];
std::uint8_t g_fakeInfo[0x100];
PngColor g_plte[300];

PngStruct* FakePng() { return reinterpret_cast<PngStruct*>(g_fakePng); }
PngInfo* FakeInfo() { return reinterpret_cast<PngInfo*>(g_fakeInfo); }

enum DecodeCall : std::uint32_t {
    kCreate = 1, kCreateInfo, kSetRead, kReadInfo, kGetIhdr, kGrayToRgb, kExpand, kBgr, kFiller, kBitmapCreate,
    kGetPlte, kStrip16, kPacking, kReadImage, kReadEnd, kDestroy,
};

PngStruct* __cdecl StubCreateReadStruct(const char* version, void* errorPtr, void* errorFn, void* warnFn) {
    Record(kCreate, U(version), U(errorPtr), U(errorFn), U(warnFn));
    return FakePng();
}
PngInfo* __cdecl StubCreateInfo(PngStruct* png) {
    Record(kCreateInfo, U(png));
    return FakeInfo();
}
void __cdecl StubSetRead(PngStruct* png, void* io, void* fn) { Record(kSetRead, U(png), U(io), U(fn)); }
void __cdecl StubReadInfo(PngStruct* png, PngInfo* info) { Record(kReadInfo, U(png), U(info)); }
std::uint32_t __cdecl StubGetIhdr(PngStruct* png, PngInfo* info, std::uint32_t* width, std::uint32_t* height,
                                  std::int32_t* bitDepth, std::int32_t* colorType, std::int32_t* interlace,
                                  std::int32_t* compression, std::int32_t* filter) {
    Record(kGetIhdr, U(png), U(info), U(compression), U(filter));
    *width = g_case->width;
    *height = g_case->height;
    *bitDepth = g_case->bitDepth;
    *colorType = g_case->colorType;
    *interlace = g_case->interlace;
    return 1;
}
void __cdecl StubGrayToRgb(PngStruct* png) { Record(kGrayToRgb, U(png)); }
void __cdecl StubExpand(PngStruct* png) { Record(kExpand, U(png)); }
void __cdecl StubBgr(PngStruct* png) { Record(kBgr, U(png)); }
void __cdecl StubFiller(PngStruct* png, std::uint32_t filler, std::int32_t location) {
    Record(kFiller, U(png), filler, static_cast<std::uint32_t>(location));
}
std::uint32_t __cdecl StubGetPlte(PngStruct* png, PngInfo* info, PngColor** palette, std::int32_t* count) {
    Record(kGetPlte, U(png), U(info), U(*palette), static_cast<std::uint32_t>(*count));
    if (g_case->plteWrites) {
        *palette = g_plte;
        *count = g_case->plteCount;
    }
    return 8;
}
void __cdecl StubStrip16(PngStruct* png) { Record(kStrip16, U(png)); }
void __cdecl StubPacking(PngStruct* png) { Record(kPacking, U(png)); }
void __cdecl StubReadImage(PngStruct* png, std::uint8_t** lines) { Record(kReadImage, U(png), U(lines)); }
void __cdecl StubReadEnd(PngStruct* png, PngInfo* info) { Record(kReadEnd, U(png), U(info)); }
void __cdecl StubDestroy(PngStruct** png, PngInfo** info, PngInfo** endInfo) {
    Record(kDestroy, png != nullptr ? U(*png) : 0xFFFFFFFF, info != nullptr ? U(*info) : 0xFFFFFFFF, U(endInfo));
    if (png != nullptr) {
        *png = nullptr;
    }
    if (info != nullptr) {
        *info = nullptr;
    }
}
void __fastcall StubBitmapCreate(Bitmap* self, void*, std::uint32_t width, std::uint32_t height, std::uint32_t bpp,
                                 std::int32_t alpha) {
    // Only the low 16 bits of the depth are passed (a WORD; the original
    // pushes a register whose upper half is left over).
    Record(kBitmapCreate, U(self), width, height, bpp & 0xFFFF, static_cast<std::uint32_t>(alpha));
    if (g_case->createSwapsPalette) {
        self->palette = g_world->palettes[1];
    }
}

const std::uintptr_t kFakeBitmapVtable[4] = {0, reinterpret_cast<std::uintptr_t>(&StubBitmapCreate), 0, 0};

struct StubbedCallee {
    std::uintptr_t address;
    const void* stub;
};

const StubbedCallee kDecodeStubs[] = {
    {kPngCreateReadStruct, reinterpret_cast<const void*>(&StubCreateReadStruct)},
    {kPngCreateInfoStruct, reinterpret_cast<const void*>(&StubCreateInfo)},
    {calls::kPngSetReadFn, reinterpret_cast<const void*>(&StubSetRead)},
    {kPngReadInfo, reinterpret_cast<const void*>(&StubReadInfo)},
    {kPngGetIhdr, reinterpret_cast<const void*>(&StubGetIhdr)},
    {kPngSetGrayToRgb, reinterpret_cast<const void*>(&StubGrayToRgb)},
    {kPngSetExpand, reinterpret_cast<const void*>(&StubExpand)},
    {kPngSetBgr, reinterpret_cast<const void*>(&StubBgr)},
    {kPngSetFiller, reinterpret_cast<const void*>(&StubFiller)},
    {kPngGetPlte, reinterpret_cast<const void*>(&StubGetPlte)},
    {kPngSetStrip16, reinterpret_cast<const void*>(&StubStrip16)},
    {kPngSetPacking, reinterpret_cast<const void*>(&StubPacking)},
    {kPngReadImage, reinterpret_cast<const void*>(&StubReadImage)},
    {kPngReadEnd, reinterpret_cast<const void*>(&StubReadEnd)},
    {kPngDestroyReadStruct, reinterpret_cast<const void*>(&StubDestroy)},
};

// The stubs in place while it lives.
class Stubs {
public:
    template <std::size_t N>
    explicit Stubs(const StubbedCallee (&callees)[N]) : callees_(callees), count_(N) {
        for (std::size_t i = 0; i < count_; ++i) {
            test::PatchJump(callees_[i].address, callees_[i].stub);
        }
    }
    ~Stubs() {
        for (std::size_t i = count_; i-- > 0;) {
            test::UnpatchJump(callees_[i].address);
        }
    }
    Stubs(const Stubs&) = delete;
    Stubs& operator=(const Stubs&) = delete;

private:
    const StubbedCallee* callees_;
    std::size_t count_;
};

void RunDecodeRecorded(DoDecodeFn fn, PicDecoder* decoder, Outcome* out) {
    __try {
        fn(decoder, nullptr);
    } __except (CaptureOutcome(GetExceptionInformation(), out)) {
    }
}

void RunDecodeGuarded(DoDecodeFn fn, PicDecoder* decoder, Outcome* out) {
    try {
        RunDecodeRecorded(fn, decoder, out);
    } catch (...) {
    }
}

struct DecodeRun {
    DecodeWorld world;
    Log log;
    Outcome outcome;
};

void RunDecode(DoDecodeFn fn, const DecodeCase& c, DecodeRun* run) {
    g_case = &c;
    g_world = &run->world;
    g_log = &run->log;
    {
        const Stubs stubs(kDecodeStubs);
        RunDecodeGuarded(fn, &run->world.decoder, &run->outcome);
    }
    g_log = nullptr;
    g_world = nullptr;
    g_case = nullptr;
}

const std::int32_t kColorTypes[] = {0, 2, 3, 4, 6, 0, 3, 0, 3, 1, 5, 7, -1, 0x100};
const std::int32_t kBitDepths[] = {1, 2, 4, 8, 16, 1, 2, 4, 8, 16, 3, 5, 7, 12, 31, 17};
const std::int32_t kDestBpps[] = {0, 0, 0, 8, 32, 32, 16, 24, 1};

void CompareDecode(test::Context& ctx, DoDecodeFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    int throws = 0;
    for (int i = 0; i < cases; ++i) {
        DecodeCase c{};
        c.width = rng.Next32();
        c.height = rng.Next32();
        c.colorType = kColorTypes[rng.Below(sizeof(kColorTypes) / sizeof(kColorTypes[0]))];
        c.bitDepth = kBitDepths[rng.Below(sizeof(kBitDepths) / sizeof(kBitDepths[0]))];
        c.interlace = rng.Chance(1, 2) ? 0 : (rng.Chance(1, 2) ? 1 : static_cast<std::int32_t>(rng.Next32()));
        c.plteWrites = !rng.Chance(1, 5);
        c.plteCount = rng.Chance(1, 8) ? -static_cast<std::int32_t>(rng.Below(5)) : static_cast<std::int32_t>(rng.Below(300));
        c.createSwapsPalette = rng.Chance(1, 4);
        rng.Fill(g_plte, sizeof(g_plte));
        rng.Fill(g_fakePng, sizeof(g_fakePng));
        rng.Fill(g_fakeInfo, sizeof(g_fakeInfo));

        auto runs = std::make_unique<DecodeRun[]>(2);
        DecodeRun& a = runs[0];
        rng.Fill(&a, sizeof(a));
        a.world.decoder.vtable = reinterpret_cast<const std::uintptr_t*>(static_cast<std::uintptr_t>(rng.Next32()));
        a.world.decoder.bitmap = &a.world.bitmap;
        a.world.decoder.destBpp = kDestBpps[rng.Below(sizeof(kDestBpps) / sizeof(kDestBpps[0]))];
        a.world.bitmap.vtable = kFakeBitmapVtable;
        a.world.bitmap.palette = a.world.palettes[0];
        a.world.bitmap.lines = reinterpret_cast<std::uint8_t**>(a.world.lines);
        a.log.count = 0;
        // A throw at one of the calls after png_create_info_struct (see the
        // known difference above), now and then.
        a.log.throwAt = rng.Chance(1, 3) ? 3 + rng.Below(14) : 0;
        a.log.throwText = rng.Chance(2, 3);
        std::memset(&a.outcome, 0, sizeof(a.outcome));
        DecodeRun& b = runs[1];
        std::memcpy(&b, &a, sizeof(b));
        b.world.decoder.bitmap = &b.world.bitmap;
        b.world.bitmap.palette = b.world.palettes[0];
        b.world.bitmap.lines = reinterpret_cast<std::uint8_t**>(b.world.lines);

        RunDecode(Original_CPNGDecoder_DoDecode, c, &a);
        RunDecode(ours, c, &b);
        // The objects' addresses differ between the runs: compare them relative.
        const auto relocate = [](DecodeRun& r) {
            const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(&r.world);
            const auto rel = [base](std::uint32_t& value) {
                if (value >= base && value < base + sizeof(DecodeWorld)) {
                    value = static_cast<std::uint32_t>(value - base) | 0x80000000u;
                }
            };
            for (std::uint32_t k = 0; k < r.log.count && k < kMaxCalls; ++k) {
                for (std::uint32_t& value : r.log.calls[k].values) {
                    rel(value);
                }
            }
            rel(reinterpret_cast<std::uint32_t&>(r.world.decoder.bitmap));
            rel(reinterpret_cast<std::uint32_t&>(r.world.bitmap.palette));
            rel(reinterpret_cast<std::uint32_t&>(r.world.bitmap.lines));
        };
        relocate(a);
        relocate(b);
        if (!S3RE_EXPECT_EQ(a.log.count, b.log.count) || !S3RE_EXPECT_MEM_EQ(a.log.calls, b.log.calls, sizeof(a.log.calls)) ||
            !S3RE_EXPECT_MEM_EQ(&a.world, &b.world, sizeof(a.world)) || !S3RE_EXPECT_EQ(a.outcome.raised, b.outcome.raised) ||
            !S3RE_EXPECT_MEM_EQ(&a.outcome, &b.outcome, sizeof(a.outcome))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: colour type %d, depth %d, interlace %d, dest bpp %d, throw at %u", i,
                     c.colorType, c.bitDepth, c.interlace, runs[0].world.decoder.destBpp, a.log.throwAt);
            DumpLogs(ctx, a.log, b.log);
            return;
        }
        throws += a.outcome.raised ? 1 : 0;
    }
    if (cases >= 300) {
        S3RE_EXPECT(throws > cases / 10);
    }
}

// Wrong: the first palette entry's alpha left at 0.
void __fastcall WrongDoDecode(PicDecoder* self, void* edx) {
    CPNGDecoder_DoDecode(self, edx);
    Bitmap* const bitmap = static_cast<Bitmap*>(self->bitmap);
    if (self->destBpp == kPaletteBpp) {
        bitmap->palette[3] = 0;
    }
}

// --- MakeBmpFromFile's case ------------------------------------------------------------

// (Above DoDecode's ids.)
enum FileCall : std::uint32_t {
    kNew = 101, kDelete, kSourceConstruct, kSourceOpen, kDecoderMakeBmp, kSourceClose, kSourceDelete,
};

struct FileCase {
    const char* fileName;
    void* bitmap;
    std::int32_t bppWanted;
    std::int32_t openResult;
};

bool MayThrow(std::uint32_t id) {
    return id != kDelete && id != kSourceDelete;
}

const FileCase* g_fileCase = nullptr;
void* g_block = nullptr;  // the CFileSource's block

std::uint32_t BlockRelation(const void* p) {
    return p == nullptr ? 0 : (p == g_block ? 1 : 2);
}

void* __cdecl StubNew(std::uint32_t size) {
    void* const block = calls::At<calls::MallocFn>(calls::kMalloc)(size);
    if (size == kFileSourceBytes && g_block == nullptr) {
        g_block = block;
    }
    Record(kNew, size, BlockRelation(block));
    return block;
}

void __cdecl StubDelete(void* block) {
    Record(kDelete, BlockRelation(block));
    calls::At<calls::FreeFn>(calls::kFree)(block);
}

void* __fastcall StubSourceDelete(DataSource* self, void*, std::uint32_t flags) {
    Record(kSourceDelete, BlockRelation(self), flags);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}
void __fastcall StubSourceClose(DataSource* self, void*) { Record(kSourceClose, BlockRelation(self)); }
std::int32_t __fastcall StubSourceOpen(DataSource* self, void*, const char* name) {
    Record(kSourceOpen, BlockRelation(self), name == g_fileCase->fileName ? 1 : 0);
    return g_fileCase->openResult;
}

const std::uintptr_t kFakeSourceVtable[4] = {
    reinterpret_cast<std::uintptr_t>(&StubSourceDelete), 0, reinterpret_cast<std::uintptr_t>(&StubSourceClose),
    reinterpret_cast<std::uintptr_t>(&StubSourceOpen)};

DataSource* __fastcall StubSourceConstruct(void* self, void*) {
    auto* const source = static_cast<DataSource*>(self);
    source->vtable = kFakeSourceVtable;
    Record(kSourceConstruct, BlockRelation(self));
    return source;
}

void __fastcall StubDecoderMakeBmp(PicDecoder* self, void*, DataSource* source, void* bitmap, std::int32_t bpp) {
    Record(kDecoderMakeBmp, U(self->vtable), BlockRelation(source), U(bitmap), static_cast<std::uint32_t>(bpp));
}

const std::uintptr_t kFakeDecoderVtable[4] = {0, 0, reinterpret_cast<std::uintptr_t>(&StubDecoderMakeBmp), 0};

const StubbedCallee kFileStubs[] = {
    {0x0061efb9, reinterpret_cast<const void*>(&StubNew)},     // operator new
    {0x0061e4ef, reinterpret_cast<const void*>(&StubDelete)},  // operator delete
    {kCFileSourceConstruct, reinterpret_cast<const void*>(&StubSourceConstruct)},
};

struct FileRun {
    PicDecoder decoder;
    Log log;
    Outcome outcome;
    std::vector<char> trace;
};

void RunFileRecorded(MakeBmpFromFileFn fn, PicDecoder* decoder, const FileCase& c, Outcome* out) {
    __try {
        fn(decoder, nullptr, c.fileName, c.bitmap, c.bppWanted);
    } __except (CaptureOutcome(GetExceptionInformation(), out)) {
    }
}

void RunFileGuarded(MakeBmpFromFileFn fn, PicDecoder* decoder, const FileCase& c, Outcome* out) {
    try {
        RunFileRecorded(fn, decoder, c, out);
    } catch (...) {
    }
}

std::vector<char> ReadAll(const char* path) {
    std::vector<char> data;
    if (FILE* file = std::fopen(path, "rb")) {
        char buffer[512];
        std::size_t n;
        while ((n = std::fread(buffer, 1, sizeof(buffer), file)) > 0) {
            data.insert(data.end(), buffer, buffer + n);
        }
        std::fclose(file);
    }
    return data;
}

void RunFile(MakeBmpFromFileFn fn, const FileCase& c, const char* tracePath, FileRun* run) {
    g_fileCase = &c;
    g_block = nullptr;
    g_log = &run->log;
    DeleteFileA(tracePath);
    {
        const Stubs stubs(kFileStubs);
        RunFileGuarded(fn, &run->decoder, c, &run->outcome);
    }
    run->trace = ReadAll(tracePath);
    DeleteFileA(tracePath);
    g_log = nullptr;
    g_block = nullptr;
    g_fileCase = nullptr;
}

void CompareFile(test::Context& ctx, MakeBmpFromFileFn ours, int cases) {
    char directory[MAX_PATH];
    GetTempPathA(MAX_PATH, directory);
    char tracePath[MAX_PATH];
    std::snprintf(tracePath, sizeof(tracePath), "%ss3re_paintlib_decode_%lu.txt", directory, GetCurrentProcessId());
    char* const savedFile = g_paintlibTraceFile;
    const std::int32_t savedLevel = g_paintlibTraceLevel;
    test::Rng& rng = ctx.rng();
    int throws = 0;
    for (int i = 0; i < cases; ++i) {
        char name[161];
        const std::uint32_t length = rng.Below(161);
        for (std::uint32_t k = 0; k < length; ++k) {
            name[k] = static_cast<char>(32 + rng.Below(95));
            if (name[k] == '%') {
                if (k + 1 < length) {
                    name[++k] = '%';  // the trace's fprintf reads the text as its format
                } else {
                    name[k] = '.';
                }
            }
        }
        name[length] = '\0';
        FileCase c{};
        c.fileName = name;
        c.bitmap = reinterpret_cast<void*>(static_cast<std::uintptr_t>(rng.Next32()));
        c.bppWanted = static_cast<std::int32_t>(rng.Next32());
        c.openResult = rng.Chance(1, 3) ? static_cast<std::int32_t>(rng.Next32() | 1) : 0;
        g_paintlibTraceLevel = static_cast<std::int32_t>(rng.Below(5)) - 2;
        g_paintlibTraceFile = rng.Chance(1, 4) ? nullptr : tracePath;
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(7) : 0;
        const bool throwText = rng.Chance(2, 3);

        FileRun runs[2];
        for (FileRun& run : runs) {
            run.decoder = PicDecoder{kFakeDecoderVtable, nullptr, nullptr, nullptr, 0, 0};
            std::memset(&run.log, 0, sizeof(run.log));
            run.log.throwAt = throwAt;
            run.log.throwText = throwText;
            std::memset(&run.outcome, 0, sizeof(run.outcome));
        }
        RunFile(Original_CPicDecoder_MakeBmpFromFile, c, tracePath, &runs[0]);
        RunFile(ours, c, tracePath, &runs[1]);
        const FileRun& a = runs[0];
        const FileRun& b = runs[1];
        if (!S3RE_EXPECT_EQ(a.log.count, b.log.count) ||
            !S3RE_EXPECT_MEM_EQ(a.log.calls, b.log.calls, sizeof(a.log.calls)) ||
            !S3RE_EXPECT_MEM_EQ(&a.decoder, &b.decoder, sizeof(a.decoder)) ||
            !S3RE_EXPECT_MEM_EQ(&a.outcome, &b.outcome, sizeof(a.outcome)) || !S3RE_EXPECT(a.trace == b.trace)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: open %d, level %d, trace file %d, throw at %u, name \"%s\"", i,
                     c.openResult, static_cast<int>(g_paintlibTraceLevel), g_paintlibTraceFile != nullptr ? 1 : 0,
                     throwAt, name);
            DumpLogs(ctx, a.log, b.log);
            break;
        }
        throws += a.outcome.raised ? 1 : 0;
    }
    g_paintlibTraceFile = savedFile;
    g_paintlibTraceLevel = savedLevel;
    if (cases >= 300) {
        S3RE_EXPECT(throws > cases / 5);
    }
}

// Wrong: passes the wanted depth plus one to MakeBmp.
void __fastcall WrongMakeBmpFromFile(PicDecoder* self, void* edx, const char* fileName, void* bitmap,
                                     std::int32_t bppWanted) {
    CPicDecoder_MakeBmpFromFile(self, edx, fileName, bitmap, bppWanted + 1);
}

}  // namespace

S3RE_TEST(PaintlibDoDecode_MatchOriginal) {
    CompareDecode(ctx, &CPNGDecoder_DoDecode, 3000);
}

S3RE_TEST(PaintlibDoDecode_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 0x5A468001, true);
    CompareDecode(probe, &WrongDoDecode, 300);
    S3RE_EXPECT(probe.failures() > 0);
}

S3RE_TEST(PaintlibMakeBmpFromFile_MatchOriginal) {
    CompareFile(ctx, &CPicDecoder_MakeBmpFromFile, 1500);
}

S3RE_TEST(PaintlibMakeBmpFromFile_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 0x5A4A0001, true);
    CompareFile(probe, &WrongMakeBmpFromFile, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::thirdparty

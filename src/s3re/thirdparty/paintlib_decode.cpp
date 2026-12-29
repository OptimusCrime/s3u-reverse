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
// searched for (docs/known_differences.md), e.g. for an exception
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
#include "thirdparty/paintlib_layout.h"
#include "thirdparty/png_calls.h"
#include "thirdparty/png_struct.h"
#include "msvc6/throw.h"
#include "msvc6/format.h"
#include "msvc6/try_finally.h"
#include "system/compiler.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
void __stdcall Crt_CxxThrowException(void* object, const void* throwInfo);  // msvc6/crt_support.cpp
Msvc6File* __cdecl HostCrt_Fopen(const char* name, const char* mode);       // msvc6/host_crt_stdio.cpp
std::int32_t __cdecl HostCrt_Fclose(Msvc6File* file);                       // msvc6/host_crt_stdio.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
void NoOp();  // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game

namespace s3re::thirdparty {

// Our replacements called here (S3RE_CALL, game/call.h).
s3re::thirdparty::CFileSource* __fastcall CFileSource_Construct(s3re::thirdparty::CFileSource* self, void*);                                          // paintlib2.cpp
std::int32_t __fastcall CPicDecoder_CalcDestBPP(s3re::thirdparty::CPicDecoder* self, void*, std::int32_t srcBpp);            // paintlib.cpp
CTextException* __fastcall CTextException_Construct(s3re::thirdparty::CTextException* self, void*, std::int32_t code, const char* text);  // paintlib2.cpp
PngStruct* __cdecl png_create_read_struct(const char* version, void* errorPtr, PngMessageFn errorFn,
                                          PngMessageFn warnFn);  // png_create_read.cpp
void* __cdecl CPNGDecoder_ReadData(PngStruct* png, std::uint8_t* data, std::uint32_t length);  // paintlib2.cpp
void __cdecl CPNGDecoder_PngError(PngStruct* png, const char* message);  // paintlib_errors.cpp

namespace {

using game::g_paintlibTraceFile;
using game::g_paintlibTraceLevel;

}  // namespace

// CPicDecoder / CPNGDecoder's fields (paintlib.cpp, paintlib_make_bmp.cpp).

namespace {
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
constexpr std::uintptr_t kPaintlibPngError = 0x005a4970;  // PaintLib's error callback (throws)
// PaintLib's warning callback does nothing (the shared NoOp 0x59f200); its
// read callback returns a pointer that libpng's type has no place for.
void __cdecl PaintlibPngWarning(PngStruct*, const char*) {}
void __cdecl PaintlibPngRead(PngStruct* png, std::uint8_t* data, std::uint32_t length) {
    CPNGDecoder_ReadData(png, data, length);
}
S3RE_FOLDED(0x0059f200, game::NoOp, PaintlibPngWarning);
S3RE_FOLDED(0x005a4610, CPNGDecoder_ReadData, PaintlibPngRead);
constexpr std::uintptr_t kCalcDestBpp = 0x005a4cc0;         // CPicDecoder::CalcDestBPP (thiscall)
S3RE_CODE_CONSTANT std::uintptr_t kCFileSourceConstruct = S3RE_CODE(0x005a9b90, CFileSource_Construct);  // thiscall
S3RE_CODE_CONSTANT std::uintptr_t kCTextExceptionConstruct = S3RE_CODE(0x005a4230, CTextException_Construct);  // thiscall (code, text)
S3RE_CODE_CONSTANT std::uintptr_t kCxxThrowException = S3RE_CODE(0x0061f027, Crt_CxxThrowException);
constexpr std::uintptr_t kFopen = 0x00621543;
constexpr std::uintptr_t kFclose = 0x00621459;

using SourceOpenFn = std::int32_t(__fastcall*)(CFileSource* self, void* edx, const char* name);
using SourceVoidFn = void(__fastcall*)(CFileSource* self, void* edx);
using SourceDeleteFn = void*(__fastcall*)(CFileSource* self, void* edx, std::uint32_t flags);
using DecoderMakeBmpFn = void(__fastcall*)(CPicDecoder* self, void* edx, CDataSource* source, CBmp* bitmap,
                                           std::int32_t bppWanted);
using ExceptionConstructFn = void*(__fastcall*)(void* self, void* edx, std::int32_t code, const char* text);
using ThrowFn = void(__stdcall*)(void* object, const void* throwInfo);

// The filter standing for the catch (CTextException) blocks: notes a
// CTextException (the clause's type descriptor 0x69a4b0), handles nothing.
constexpr char kTextExceptionName[] = ".?AVCTextException@@";
int NoteTextException(msvc6::Thrown pointers, bool* seen) {
    if (msvc6::MatchPointerCatch(pointers, game::type_descriptor::kCTextException, kTextExceptionName)
            .matched) {
        *seen = true;
    }
    return msvc6::kNotCaught;
}

// --- DoDecode ------------------------------------------------------------------

void CalcDestBpp(CPicDecoder* self, std::int32_t srcBpp) {
    S3RE_CALL(kCalcDestBpp, CPicDecoder_CalcDestBPP)(self, nullptr, srcBpp);
}

// The grey ramp of an 8-bit grey image (0x5a4811..0x5a484d).
void FillGreyPalette(CPicDecoder* self, std::int32_t bitDepth) {
    const std::int32_t entries = static_cast<std::int32_t>(1u << (bitDepth & 31));
    for (std::int32_t i = 0; i < entries; ++i) {
        const std::int32_t grey = static_cast<std::int32_t>(static_cast<std::uint32_t>(i) * kMaxGrey) / (entries - 1);
        std::uint8_t* const entry =
            self->bitmap->palette + (static_cast<std::uint32_t>(i) & kPaletteEntryMask) * 4;
        entry[3] = kOpaque;
        entry[2] = static_cast<std::uint8_t>(grey);
        entry[1] = static_cast<std::uint8_t>(grey);
        entry[0] = static_cast<std::uint8_t>(grey);
    }
}

// The PNG's palette into the bitmap's (0x5a4862..0x5a48c5).
void CopyPalette(CPicDecoder* self, PngStruct* png, PngInfo* info) {
    PngColor* palette = nullptr;
    std::int32_t count = 0;
    S3RE_CALL(kPngGetPlte, png_get_PLTE)(png, info, &palette, &count);
    for (std::int32_t i = 0; i < count; ++i) {
        const PngColor color = palette[i];
        std::uint8_t* const entry =
            self->bitmap->palette + (static_cast<std::uint32_t>(i) & kPaletteEntryMask) * 4;
        entry[2] = color.red;
        entry[1] = color.green;
        entry[0] = color.blue;
        entry[3] = kOpaque;
    }
}

// The try block of DoDecode (0x5a46a3..0x5a4919); png and info are the
// function's locals, which the catch block reads.
void DecodePng(CPicDecoder* self, PngStruct** png, PngInfo** info) {
    *png = S3RE_CALL(kPngCreateReadStruct, png_create_read_struct)(game::texts::kPaintlibPngVersion, nullptr,
                                                                   S3RE_CALL(kPaintlibPngError, CPNGDecoder_PngError),
                                                                   S3RE_CALL(0x0059f200, PaintlibPngWarning));
    *info = S3RE_CALL(kPngCreateInfoStruct, png_create_info_struct)(*png);
    S3RE_CALL(calls::kPngSetReadFn, png_set_read_fn)(*png, self->source, S3RE_CALL(0x005a4610, PaintlibPngRead));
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
            if (self->dest_bpp != kTrueColorBpp) {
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
            if (bitDepth != kSixteenBitDepth && self->dest_bpp != kTrueColorBpp) {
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

    if (self->dest_bpp == kTrueColorBpp) {
        S3RE_CALL(kPngSetBgr, png_set_bgr)(*png);
        if (!alpha) {
            S3RE_CALL(kPngSetFiller, png_set_filler)(*png, kFillerOpaque, kFillerAfter);
        }
    }
    CBmp* const bitmap = self->bitmap;
    bitmap->Create(
        static_cast<std::int32_t>(width), static_cast<std::int32_t>(height), static_cast<std::uint16_t>(self->dest_bpp), alpha ? 1 : 0);

    if (colorType == kColorGray && self->dest_bpp != kTrueColorBpp) {
        FillGreyPalette(self, bitDepth);
    }
    if (self->dest_bpp != kTrueColorBpp) {
        CopyPalette(self, *png, *info);
    }
    if (bitDepth == kSixteenBitDepth) {
        S3RE_CALL(kPngSetStrip16, png_set_strip_16)(*png);
    }
    if (bitDepth < kByteDepth) {
        S3RE_CALL(kPngSetPacking, png_set_packing)(*png);
    }
    S3RE_CALL(kPngReadImage, png_read_image)(*png, self->bitmap->lines);
    S3RE_CALL(kPngReadEnd, png_read_end)(*png, *info);
    S3RE_CALL(kPngDestroyReadStruct, png_destroy_read_struct)(png, info, nullptr);
}

// --- MakeBmpFromFile -------------------------------------------------------------

// Appends the text to PaintLib's trace file at trace level `minimum` and up.
void Trace(const char* text, std::int32_t minimum) {
    if (g_paintlibTraceLevel < minimum || g_paintlibTraceFile == nullptr) {
        return;
    }
    msvc6::Msvc6File* const file =
        S3RE_CALL(kFopen, msvc6::HostCrt_Fopen)(g_paintlibTraceFile, game::texts::kPaintlibTraceMode);
    if (file == nullptr) {
        return;
    }
    // The text as the format, as in the original.
    S3RE_CALL(calls::kFprintf, msvc6::HostCrt_Fprintf)(file, text);
    S3RE_CALL(kFclose, msvc6::HostCrt_Fclose)(file);
}

// new CFileSource (0x5a4a81..0x5a4aa4): the block is deleted when the
// constructor throws (the original's EH state 1); null without memory.
CFileSource* NewFileSource() {
    auto* const block = static_cast<CFileSource*>(msvc6::GameOperatorNew(sizeof(CFileSource)));
    if (block == nullptr) {
        return nullptr;
    }
    CFileSource* source = nullptr;
    S3RE_TRY {
        source = S3RE_CALL(kCFileSourceConstruct, CFileSource_Construct)(block, nullptr);
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            msvc6::GameOperatorDelete(block);
        }
    } S3RE_END;
    return source;
}

// "Opening %s failed" (0x5a4abe..0x5a4b43): traced, then thrown.
[[noreturn]] void ThrowOpeningFailed(std::int32_t code, const char* fileName) {
    char opening[kMessageBytes];
    char text[kMessageBytes];
    msvc6::Sprintf(opening, game::texts::kPaintlibOpeningFailed, fileName);
    msvc6::Sprintf(text, game::texts::kPaintlibDecoderError, opening);
    Trace(text, kErrorTraceLevel);
    msvc6::ObjectBytes<CTextException> exception;  // destroyed through the throw info
    S3RE_CALL(kCTextExceptionConstruct, CTextException_Construct)(exception.get(), nullptr, code, text);
    msvc6::ThrowObject(exception.get(), game::throw_info::kCTextException);
    S3RE_UNREACHABLE();
}

// The try block of MakeBmpFromFile (0x5a4a81..0x5a4b5d); `source` is the
// function's local, which the catch block reads.
void DecodeFile(CPicDecoder* self, const char* fileName, CBmp* bitmap, std::int32_t bppWanted, CFileSource** source) {
    CFileSource* const created = NewFileSource();
    *source = created;
    const std::uint32_t error = created->Open(fileName);
    if (error != 0) {
        ThrowOpeningFailed(static_cast<std::int32_t>(error), fileName);
    }
    self->MakeBmp(created, bitmap, bppWanted);
    created->Close();
}

void DeleteSource(CFileSource* source) {
    delete source;  // the deleting destructor (vtable slot 0) with flag 1
}

}  // namespace

void __fastcall CPNGDecoder_DoDecode(CPNGDecoder* self, void* edx);
void __fastcall CPicDecoder_MakeBmpFromFile(CPicDecoder* self, void* edx, const char* fileName, CBmp* bitmap,
                                            std::int32_t bppWanted);

using DoDecodeFn = decltype(&CPNGDecoder_DoDecode);
S3RE_HOOK(0x005a4680, CPNGDecoder_DoDecode, DoDecodeFn, Original_CPNGDecoder_DoDecode, CPNGDecoder_DoDecode);
using MakeBmpFromFileFn = decltype(&CPicDecoder_MakeBmpFromFile);
S3RE_HOOK(0x005a4a00, CPicDecoder_MakeBmpFromFile, MakeBmpFromFileFn, Original_CPicDecoder_MakeBmpFromFile,
          CPicDecoder_MakeBmpFromFile);

// Purpose: Decodes a PNG (the online lobby's banner) with libpng into the
// decoder's bitmap, choosing 8 bits with a palette or 32-bit BGRA.
void CPNGDecoder::DoDecode() {
    PngStruct* png = nullptr;
    PngInfo* info = nullptr;
    bool exception = false;
    S3RE_TRY {
        S3RE_TRY_CATCH {
            DecodePng(this, &png, &info);
        } S3RE_CATCH(NoteTextException(S3RE_THROWN, &exception)) {
        } S3RE_CATCH_END
    } S3RE_FINALLY {
        if (S3RE_UNWINDING && exception) {  // the catch block 0x5a4932
            S3RE_CALL(kPngDestroyReadStruct, png_destroy_read_struct)(&png, &info, nullptr);
        }
    } S3RE_END;
}

void __fastcall CPNGDecoder_DoDecode(CPNGDecoder* self, void* /*edx*/) {
    self->CPNGDecoder::DoDecode();
}

// Purpose: Loads a picture file (the lobby's banner, Banner\Banner.png)
// into a bitmap: opens it as a PaintLib file source and decodes it.
void CPicDecoder::MakeBmpFromFile(const char* fileName, CBmp* target, std::int32_t bppWanted) {
    char message[kMessageBytes];
    msvc6::Sprintf(message, game::texts::kPaintlibDecodingFile, fileName);
    Trace(message, kDecodingTraceLevel);
    CFileSource* source = nullptr;
    bool exception = false;
    S3RE_TRY {
        S3RE_TRY_CATCH {
            DecodeFile(this, fileName, target, bppWanted, &source);
        } S3RE_CATCH(NoteTextException(S3RE_THROWN, &exception)) {
        } S3RE_CATCH_END
    } S3RE_FINALLY {
        if (S3RE_UNWINDING && exception) {  // the catch block 0x5a4b86
            DeleteSource(source);
        }
    } S3RE_END;
    DeleteSource(source);
}

void __fastcall CPicDecoder_MakeBmpFromFile(CPicDecoder* self, void* /*edx*/, const char* fileName, CBmp* bitmap,
                                            std::int32_t bppWanted) {
    self->CPicDecoder::MakeBmpFromFile(fileName, bitmap, bppWanted);
}

}  // namespace s3re::thirdparty

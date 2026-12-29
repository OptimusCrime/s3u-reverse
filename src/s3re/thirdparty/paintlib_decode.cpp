// PaintLib's PNG decode and its file entry point (re/picture_code.md):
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
// through without the cleanup).
// Known difference: an exception from png_create_read_struct or
// png_create_info_struct reaches the original's catch with the png / info
// locals not yet set (stack garbage passed to png_destroy_read_struct);
// ours are null. Only out-of-memory gets there (PaintLib's own version
// string matches).
// EAX is not used by the callers.

#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "thirdparty/paintlib_layout.h"
#include "thirdparty/png_calls.h"
#include "thirdparty/png_struct.h"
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
// Our replacements called here.
Msvc6File* HostCrt_Fopen(const char* name, const char* mode);       // msvc6/host_crt_stdio.cpp
std::int32_t HostCrt_Fclose(Msvc6File* file);                       // msvc6/host_crt_stdio.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
void NoOp();  // game/ai/ai_constant_slots.cpp
}  // namespace s3re::game

namespace s3re::thirdparty {

// Our replacements called here.
std::int32_t CPicDecoder_CalcDestBPP(s3re::thirdparty::CPicDecoder* self, std::int32_t srcBpp);            // paintlib.cpp
PngStruct* png_create_read_struct(const char* version, void* errorPtr, PngMessageFn errorFn,
                                  PngMessageFn warnFn);  // png_create_read.cpp
void* CPNGDecoder_ReadData(PngStruct* png, std::uint8_t* data, std::uint32_t length);  // paintlib2.cpp
void CPNGDecoder_PngError(PngStruct* png, const char* message);  // paintlib_errors.cpp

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

constexpr std::int32_t kDecodingTraceLevel = 1;  // "--- Decoding file" is traced from level 1
constexpr std::int32_t kErrorTraceLevel = 0;
constexpr std::size_t kMessageBytes = 256;

// libpng and PaintLib functions DoDecode calls (cdecl unless noted).
// PaintLib's warning callback does nothing (the shared NoOp 0x59f200); its
// read callback returns a pointer that libpng's type has no place for.
void PaintlibPngWarning(PngStruct*, const char*) {}
void PaintlibPngRead(PngStruct* png, std::uint8_t* data, std::uint32_t length) {
    CPNGDecoder_ReadData(png, data, length);
}

// --- DoDecode ------------------------------------------------------------------

void CalcDestBpp(CPicDecoder* self, std::int32_t srcBpp) {
    CPicDecoder_CalcDestBPP(self, srcBpp);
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
    png_get_PLTE(png, info, &palette, &count);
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
    *png = png_create_read_struct(game::texts::kPaintlibPngVersion, nullptr,
                                  &CPNGDecoder_PngError,
                                  &PaintlibPngWarning);
    *info = png_create_info_struct(*png);
    png_set_read_fn(*png, self->source, &PaintlibPngRead);
    png_read_info(*png, *info);
    std::uint32_t width;
    std::uint32_t height;
    std::int32_t bitDepth;
    std::int32_t colorType;
    std::int32_t interlace;
    png_get_IHDR(*png, *info, &width, &height, &bitDepth, &colorType, &interlace, nullptr,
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
                png_set_gray_to_rgb(*png);
                png_set_expand(*png);
            }
            break;
        case kColorGrayAlpha:
            CalcDestBpp(self, kTrueColorBpp);
            png_set_gray_to_rgb(*png);
            png_set_expand(*png);
            alpha = true;
            break;
        case kColorPalette:
            if (bitDepth != kSixteenBitDepth && self->dest_bpp != kTrueColorBpp) {
                CalcDestBpp(self, kPaletteBpp);
            } else {
                png_set_expand(*png);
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
        png_set_bgr(*png);
        if (!alpha) {
            png_set_filler(*png, kFillerOpaque, kFillerAfter);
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
        png_set_strip_16(*png);
    }
    if (bitDepth < kByteDepth) {
        png_set_packing(*png);
    }
    png_read_image(*png, self->bitmap->lines);
    png_read_end(*png, *info);
    png_destroy_read_struct(png, info, nullptr);
}

// --- MakeBmpFromFile -------------------------------------------------------------

// Appends the text to PaintLib's trace file at trace level `minimum` and up.
void Trace(const char* text, std::int32_t minimum) {
    if (g_paintlibTraceLevel < minimum || g_paintlibTraceFile == nullptr) {
        return;
    }
    msvc6::Msvc6File* const file =
        msvc6::HostCrt_Fopen(g_paintlibTraceFile, game::texts::kPaintlibTraceMode);
    if (file == nullptr) {
        return;
    }
    // The text as the format, as in the original.
    msvc6::HostCrt_Fprintf(file, text);
    msvc6::HostCrt_Fclose(file);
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
        source = ::new (block) CFileSource();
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
    throw CTextException(code, text);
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

void CPicDecoder_MakeBmpFromFile(CPicDecoder* self, const char* fileName, CBmp* bitmap,
                                 std::int32_t bppWanted);

S3RE_METHOD(0x005a4680, CPNGDecoder::DoDecode);
S3RE_FUNCTION(0x005a4a00, CPicDecoder_MakeBmpFromFile);

// Purpose: Decodes a PNG (the online lobby's banner) with libpng into the
// decoder's bitmap, choosing 8 bits with a palette or 32-bit BGRA.
void CPNGDecoder::DoDecode() {
    PngStruct* png = nullptr;
    PngInfo* info = nullptr;
    try {
        DecodePng(this, &png, &info);
    } catch (const CTextException&) {  // 0x5a4932
        png_destroy_read_struct(&png, &info, nullptr);
        throw;
    }
}

// Purpose: Loads a picture file (the lobby's banner, Banner\Banner.png)
// into a bitmap: opens it as a PaintLib file source and decodes it.
void CPicDecoder::MakeBmpFromFile(const char* fileName, CBmp* target, std::int32_t bppWanted) {
    char message[kMessageBytes];
    msvc6::Sprintf(message, game::texts::kPaintlibDecodingFile, fileName);
    Trace(message, kDecodingTraceLevel);
    CFileSource* source = nullptr;
    try {
        DecodeFile(this, fileName, target, bppWanted, &source);
    } catch (const CTextException&) {  // 0x5a4b86
        DeleteSource(source);
        throw;
    }
    DeleteSource(source);
}

void CPicDecoder_MakeBmpFromFile(CPicDecoder* self, const char* fileName, CBmp* bitmap,
                                 std::int32_t bppWanted) {
    self->CPicDecoder::MakeBmpFromFile(fileName, bitmap, bppWanted);
}

}  // namespace s3re::thirdparty

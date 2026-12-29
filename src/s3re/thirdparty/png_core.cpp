// libpng 1.0.2's small helpers (png.c, pngrio.c, pngget.c, pngrtran.c's
// setters, pngrutil.c's CRC handling), statically linked into S3.EXE for
// PaintLib's PNG decoder (re/picture_code.md). All cdecl.
//
// png_sig_cmp (0x005a4de0): (sig, start, num_to_check): memcmp of bytes
//   start.. of the PNG signature (-1 / 0 / 1); 0 for nothing to check.
// png_reset_crc (0x005a4ec0): crc (+0x108) = crc32(0, null, 0).
// png_calculate_crc (0x005a4ee0): (png_ptr, ptr, length): updates crc unless
//   the flags (+0x64) say to ignore it: for an ancillary chunk (lower-case
//   first letter) when both CRC_ANCILLARY_USE and _NOWARN are set, for a
//   critical one when CRC_CRITICAL_IGNORE is set.
// png_get_io_ptr (0x005a5020): io_ptr (+0x5c).
// png_read_data (0x005a9ac0): (png_ptr, data, length): read_data_fn (+0x50),
//   png_error("Call to NULL read function") without one.
// png_set_read_fn (0x005a9af0): (png_ptr, io_ptr, read_data_fn): a null
//   function becomes png_default_read_data; a set write_data_fn is cleared
//   with two warnings; output_flush_fn (+0x144) is cleared.
// png_default_read_data (0x005a9b50): fread from the FILE* io_ptr,
//   png_error("Read Error") on a short read.
// png_get_uint_32 (0x005aa8d0): a big-endian dword.
// png_crc_read (0x005aa900): png_read_data + png_calculate_crc.
// png_crc_error (0x005aaa80): reads the chunk's 4 CRC bytes; 1 if the CRC is
//   checked and differs from crc, else 0.
// png_crc_finish (0x005aa930): (png_ptr, skip): reads and checksums the rest
//   of a chunk through zbuf (+0xa4, size +0xa8), then png_crc_error
//   (inlined); a CRC error is a chunk warning (ancillary chunk without
//   CRC_ANCILLARY_NOWARN, or critical with CRC_CRITICAL_USE) or a chunk
//   error; returns 1 after a warning, else 0.
// png_set_bgr (0x005a5dc0), png_set_strip_16 (0x005a61f0), png_set_expand
//   (0x005a6200), png_set_gray_to_rgb (0x005a6210): set a transformation
//   bit (+0x68).
// png_set_packing (0x005a5dd0): below 8 bits per sample, PACK and
//   usr_bit_depth (+0x120) = 8.
// png_set_interlace_handling (0x005a5df0): 7 passes and INTERLACE for an
//   interlaced image (+0x11b), else 1.
// png_set_filler (0x005a5e20): (png_ptr, filler, location): FILLER, filler
//   (+0x126) = the low byte, flag FILLER_AFTER for location 1.
// png_get_IHDR (0x005a9990): copies the header fields of the info struct
//   through the pointers (all of png_ptr, info, width, height, bit_depth,
//   color_type must be set; the other three are optional) and warns when the
//   width is too large for a 2 GB row; 1, or 0 for a missing pointer.
// png_get_PLTE (0x005a9a80): the palette and its size, PNG_INFO_PLTE (8), or
//   0 without one.

#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "thirdparty/png_calls.h"
#include "thirdparty/png_struct.h"

#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace s3re::thirdparty {

using game::g_pngSignature;

namespace {

constexpr std::uint32_t kSignatureBytes = 8;
constexpr std::uint32_t kCrcBytes = 4;
constexpr std::uint32_t kFillerAfter = 1;      // PNG_FILLER_AFTER
constexpr std::uint32_t kAdam7Passes = 7;
constexpr std::uint8_t kPackedDepth = 8;
constexpr std::uint32_t kMaxRowBytes = 0x7fffffff;  // PNG_MAX_UINT

std::uint32_t BigEndian32(const std::uint8_t* bytes) {
    return (((((static_cast<std::uint32_t>(bytes[0]) << 8) + bytes[1]) << 8) + bytes[2]) << 8) + bytes[3];
}

// Whether the current chunk's CRC is checked (png_calculate_crc and
// png_crc_error both start with this).
bool NeedsCrc(const PngStruct* png) {
    if ((png->chunk_name[0] & kPngChunkAncillary) != 0) {
        return (png->flags & kPngFlagCrcAncillaryMask) != kPngFlagCrcAncillaryMask;
    }
    return (png->flags & kPngFlagCrcCriticalIgnore) == 0;
}

// png_crc_read's body (inlined into png_crc_finish).
void ReadAndChecksum(PngStruct* png, std::uint8_t* data, std::uint32_t length) {
    S3RE_CALL(calls::kPngReadData, png_read_data)(png, data, length);
    S3RE_CALL(calls::kPngCalculateCrc, png_calculate_crc)(png, data, length);
}

// png_crc_error's body (inlined into png_crc_finish).
bool CrcMismatch(PngStruct* png) {
    const bool need = NeedsCrc(png);
    std::uint8_t bytes[kCrcBytes];
    S3RE_CALL(calls::kPngReadData, png_read_data)(png, bytes, kCrcBytes);
    return need && BigEndian32(bytes) != png->crc;
}

}  // namespace

using PngVoidFn = void(__cdecl*)(PngStruct* png);

std::int32_t __cdecl png_sig_cmp(const std::uint8_t* sig, std::uint32_t start, std::uint32_t count);
void __cdecl png_reset_crc(PngStruct* png);
void __cdecl png_calculate_crc(PngStruct* png, std::uint8_t* data, std::uint32_t length);
void* __cdecl png_get_io_ptr(PngStruct* png);
void __cdecl png_read_data(PngStruct* png, std::uint8_t* data, std::uint32_t length);
void __cdecl png_set_read_fn(PngStruct* png, void* io, PngDataFn readFn);
void __cdecl png_default_read_data(PngStruct* png, std::uint8_t* data, std::uint32_t length);
std::uint32_t __cdecl png_get_uint_32(const std::uint8_t* bytes);
void __cdecl png_crc_read(PngStruct* png, std::uint8_t* data, std::uint32_t length);
std::int32_t __cdecl png_crc_error(PngStruct* png);
std::int32_t __cdecl png_crc_finish(PngStruct* png, std::uint32_t skip);
void __cdecl png_set_bgr(PngStruct* png);
void __cdecl png_set_strip_16(PngStruct* png);
void __cdecl png_set_expand(PngStruct* png);
void __cdecl png_set_gray_to_rgb(PngStruct* png);
void __cdecl png_set_packing(PngStruct* png);
std::int32_t __cdecl png_set_interlace_handling(PngStruct* png);
void __cdecl png_set_filler(PngStruct* png, std::uint32_t filler, std::int32_t location);
std::uint32_t __cdecl png_get_IHDR(PngStruct* png, const PngInfo* info, std::uint32_t* width, std::uint32_t* height,
                                   std::int32_t* bitDepth, std::int32_t* colorType, std::int32_t* interlace,
                                   std::int32_t* compression, std::int32_t* filter);
std::uint32_t __cdecl png_get_PLTE(PngStruct* png, const PngInfo* info, PngColor** palette, std::int32_t* count);

using SigCmpFn = decltype(&png_sig_cmp);
S3RE_HOOK(0x005a4de0, png_sig_cmp, SigCmpFn, Original_png_sig_cmp, png_sig_cmp);
S3RE_HOOK(0x005a4ec0, png_reset_crc, decltype(&png_reset_crc), Original_png_reset_crc, png_reset_crc);
S3RE_HOOK(0x005a4ee0, png_calculate_crc, decltype(&png_calculate_crc), Original_png_calculate_crc, png_calculate_crc);
using GetIoPtrFn = decltype(&png_get_io_ptr);
S3RE_HOOK(0x005a5020, png_get_io_ptr, GetIoPtrFn, Original_png_get_io_ptr, png_get_io_ptr);
S3RE_HOOK(0x005a9ac0, png_read_data, decltype(&png_read_data), Original_png_read_data, png_read_data);
using SetReadFn = decltype(&png_set_read_fn);
S3RE_HOOK(0x005a9af0, png_set_read_fn, SetReadFn, Original_png_set_read_fn, png_set_read_fn);
S3RE_HOOK(0x005a9b50, png_default_read_data, decltype(&png_default_read_data), Original_png_default_read_data, png_default_read_data);
using GetUint32Fn = decltype(&png_get_uint_32);
S3RE_HOOK(0x005aa8d0, png_get_uint_32, GetUint32Fn, Original_png_get_uint_32, png_get_uint_32);
S3RE_HOOK(0x005aa900, png_crc_read, decltype(&png_crc_read), Original_png_crc_read, png_crc_read);
using CrcErrorFn = decltype(&png_crc_error);
S3RE_HOOK(0x005aaa80, png_crc_error, CrcErrorFn, Original_png_crc_error, png_crc_error);
using CrcFinishFn = decltype(&png_crc_finish);
S3RE_HOOK(0x005aa930, png_crc_finish, CrcFinishFn, Original_png_crc_finish, png_crc_finish);
S3RE_HOOK(0x005a5dc0, png_set_bgr, decltype(&png_set_bgr), Original_png_set_bgr, png_set_bgr);
S3RE_HOOK(0x005a61f0, png_set_strip_16, decltype(&png_set_strip_16), Original_png_set_strip_16, png_set_strip_16);
S3RE_HOOK(0x005a6200, png_set_expand, decltype(&png_set_expand), Original_png_set_expand, png_set_expand);
S3RE_HOOK(0x005a6210, png_set_gray_to_rgb, decltype(&png_set_gray_to_rgb), Original_png_set_gray_to_rgb, png_set_gray_to_rgb);
S3RE_HOOK(0x005a5dd0, png_set_packing, decltype(&png_set_packing), Original_png_set_packing, png_set_packing);
using InterlaceFn = decltype(&png_set_interlace_handling);
S3RE_HOOK(0x005a5df0, png_set_interlace_handling, InterlaceFn, Original_png_set_interlace_handling,
          png_set_interlace_handling);
using SetFillerFn = decltype(&png_set_filler);
S3RE_HOOK(0x005a5e20, png_set_filler, SetFillerFn, Original_png_set_filler, png_set_filler);
using GetIhdrFn = decltype(&png_get_IHDR);
S3RE_HOOK(0x005a9990, png_get_IHDR, GetIhdrFn, Original_png_get_IHDR, png_get_IHDR);
using GetPlteFn = decltype(&png_get_PLTE);
S3RE_HOOK(0x005a9a80, png_get_PLTE, GetPlteFn, Original_png_get_PLTE, png_get_PLTE);

// Purpose: Checks bytes of a file against the PNG signature.
std::int32_t __cdecl png_sig_cmp(const std::uint8_t* sig, std::uint32_t start, std::uint32_t count) {
    if (count > kSignatureBytes) {
        count = kSignatureBytes;
    } else if (count < 1) {
        return 0;
    }
    if (start > kSignatureBytes - 1) {
        return 0;
    }
    if (start + count > kSignatureBytes) {
        count = kSignatureBytes - start;
    }
    for (std::uint32_t i = start; i < start + count; ++i) {  // memcmp: -1 / 1 at the first difference
        if (sig[i] != g_pngSignature[i]) {
            return sig[i] < g_pngSignature[i] ? -1 : 1;
        }
    }
    return 0;
}

// Purpose: Starts the CRC of a new chunk.
void __cdecl png_reset_crc(PngStruct* png) {
    png->crc = S3RE_CALL(calls::kCrc32, zlib_crc32)(0, nullptr, 0);
}

// Purpose: Adds chunk bytes to the running CRC (unless CRCs are ignored for
// this kind of chunk).
void __cdecl png_calculate_crc(PngStruct* png, std::uint8_t* data, std::uint32_t length) {
    if (NeedsCrc(png)) {
        png->crc = S3RE_CALL(calls::kCrc32, zlib_crc32)(png->crc, data, length);
    }
}

// Purpose: The user pointer of the read callback (PaintLib's CDataSource).
void* __cdecl png_get_io_ptr(PngStruct* png) {
    return png->io_ptr;
}

// Purpose: Reads bytes of the PNG file through the installed read callback.
void __cdecl png_read_data(PngStruct* png, std::uint8_t* data, std::uint32_t length) {
    if (png->read_data_fn == nullptr) {
        S3RE_CALL(calls::kPngError, png_error)(png, game::texts::kPngNullReadFn);
        return;
    }
    png->read_data_fn(png, data, length);
}

// Purpose: Installs the read callback and its user pointer (PaintLib reads
// from its CDataSource).
void __cdecl png_set_read_fn(PngStruct* png, void* io, PngDataFn readFn) {
    png->io_ptr = io;
    png->read_data_fn = readFn != nullptr ? readFn : S3RE_CALL(calls::kPngDefaultReadData, png_default_read_data);
    if (png->write_data_fn != nullptr) {
        png->write_data_fn = nullptr;
        S3RE_CALL(calls::kPngWarning, png_warning)(png, game::texts::kPngBothRwFn1);
        S3RE_CALL(calls::kPngWarning, png_warning)(png, game::texts::kPngBothRwFn2);
    }
    png->output_flush_fn = nullptr;
}

// Purpose: libpng's default read callback, reading from a C FILE.
void __cdecl png_default_read_data(PngStruct* png, std::uint8_t* data, std::uint32_t length) {
    const std::size_t read =
        S3RE_CALL(calls::kFread, msvc6::HostCrt_Fread)(data, 1, length, static_cast<s3re::msvc6::Msvc6File*>(png->io_ptr));
    if (read != length) {
        S3RE_CALL(calls::kPngError, png_error)(png, game::texts::kPngReadError);
    }
}

// Purpose: Reads a big-endian dword of the PNG format.
std::uint32_t __cdecl png_get_uint_32(const std::uint8_t* bytes) {
    return BigEndian32(bytes);
}

// Purpose: Reads chunk data and adds it to the chunk's CRC.
void __cdecl png_crc_read(PngStruct* png, std::uint8_t* data, std::uint32_t length) {
    ReadAndChecksum(png, data, length);
}

// Purpose: Reads a chunk's stored CRC and says whether it doesn't match.
std::int32_t __cdecl png_crc_error(PngStruct* png) {
    return CrcMismatch(png) ? 1 : 0;
}

// Purpose: Skips the rest of a chunk (still checksummed) and checks its CRC.
std::int32_t __cdecl png_crc_finish(PngStruct* png, std::uint32_t skip) {
    const std::uint32_t step = png->zbuf_size;
    std::uint32_t left = skip;
    for (; left > step; left -= step) {
        ReadAndChecksum(png, png->zbuf, png->zbuf_size);  // re-read per round, as the original
    }
    if (left != 0) {
        ReadAndChecksum(png, png->zbuf, left);
    }
    if (!CrcMismatch(png)) {
        return 0;
    }
    const bool ancillary = (png->chunk_name[0] & kPngChunkAncillary) != 0;
    if ((ancillary && (png->flags & kPngFlagCrcAncillaryNoWarn) == 0) ||
        (!ancillary && (png->flags & kPngFlagCrcCriticalUse) != 0)) {
        S3RE_CALL(calls::kPngChunkWarning, png_chunk_warning)(png, game::texts::kPngCrcError);
    } else {
        S3RE_CALL(calls::kPngChunkError, png_chunk_error)(png, game::texts::kPngCrcError);
    }
    return 1;
}

// Purpose: Asks for BGR instead of RGB output.
void __cdecl png_set_bgr(PngStruct* png) {
    png->transformations |= kPngBgr;
}

// Purpose: Asks for 16-bit samples to be cut to 8 bits.
void __cdecl png_set_strip_16(PngStruct* png) {
    png->transformations |= kPngStrip16;
}

// Purpose: Asks for palette and low-depth images to be expanded.
void __cdecl png_set_expand(PngStruct* png) {
    png->transformations |= kPngExpand;
}

// Purpose: Asks for grey images to be turned into RGB.
void __cdecl png_set_gray_to_rgb(PngStruct* png) {
    png->transformations |= kPngGrayToRgb;
}

// Purpose: Asks for samples below 8 bits to be unpacked to a byte each.
void __cdecl png_set_packing(PngStruct* png) {
    if (png->bit_depth < kPackedDepth) {
        png->transformations |= kPngPack;
        png->usr_bit_depth = kPackedDepth;
    }
}

// Purpose: Asks libpng to deinterlace; returns how many passes to read.
std::int32_t __cdecl png_set_interlace_handling(PngStruct* png) {
    if (png->interlaced == 0) {
        return 1;
    }
    png->transformations |= kPngInterlace;
    return kAdam7Passes;
}

// Purpose: Asks for a filler byte to be added to each pixel (RGB to 32 bits).
void __cdecl png_set_filler(PngStruct* png, std::uint32_t filler, std::int32_t location) {
    png->transformations |= kPngFiller;
    png->filler = static_cast<std::uint8_t>(filler);
    if (location == static_cast<std::int32_t>(kFillerAfter)) {
        png->flags |= kPngFlagFillerAfter;
    } else {
        png->flags &= ~kPngFlagFillerAfter;
    }
}

// Purpose: Returns a PNG's header fields (size, depth, colour type...).
std::uint32_t __cdecl png_get_IHDR(PngStruct* png, const PngInfo* info, std::uint32_t* width, std::uint32_t* height,
                                   std::int32_t* bitDepth, std::int32_t* colorType, std::int32_t* interlace,
                                   std::int32_t* compression, std::int32_t* filter) {
    if (png == nullptr || info == nullptr || width == nullptr || height == nullptr || bitDepth == nullptr ||
        colorType == nullptr) {
        return 0;
    }
    *width = info->width;
    *height = info->height;
    *bitDepth = info->bit_depth;
    *colorType = info->color_type;
    if (compression != nullptr) {
        *compression = info->compression_type;
    }
    if (filter != nullptr) {
        *filter = info->filter_type;
    }
    if (interlace != nullptr) {
        *interlace = info->interlace_type;
    }
    // Read back through the pointers, as the original.
    const std::int32_t type = *colorType;
    std::int32_t channels = type == static_cast<std::int32_t>(kPngColorTypePalette)
                                ? 1
                                : static_cast<std::int32_t>((type & kPngColorMaskColor) | 1);
    if ((type & kPngColorMaskAlpha) != 0) {
        ++channels;
    }
    const std::int32_t bytesPerPixel = (channels * *bitDepth + 7) >> 3;
    if (*width > kMaxRowBytes / static_cast<std::uint32_t>(bytesPerPixel)) {
        S3RE_CALL(calls::kPngWarning, png_warning)(png, game::texts::kPngWidthTooLarge);
    }
    return 1;
}

// Purpose: Returns a PNG's palette, if it has one.
std::uint32_t __cdecl png_get_PLTE(PngStruct* png, const PngInfo* info, PngColor** palette, std::int32_t* count) {
    if (png == nullptr || info == nullptr || (info->valid & kPngInfoPlte) == 0 || palette == nullptr) {
        return 0;
    }
    *palette = info->palette;
    *count = info->num_palette;
    return kPngInfoPlte;
}

}  // namespace s3re::thirdparty

// libpng 1.0.2's chunk handlers (pngrutil.c), statically linked into S3.EXE
// (re/picture_code.md). Each is called by png_read_info / png_read_end with
// the chunk's length after its name was read (and the CRC started over it);
// it reads the data, checks the CRC (png_crc_finish, which the original has
// inlined everywhere) and stores the values with the matching png_set_*.
// All cdecl: (png_ptr, info_ptr, length).
//
// png_handle_IHDR (0x005aab20): the image header: size, bit depth, colour
//   type, interlacing; channels, pixel depth and rowbytes; png_set_IHDR.
// png_handle_IEND (0x005ab300): the end; an error without IHDR and IDAT.
// png_handle_sBIT (0x005ab8b0), png_handle_tRNS (0x005ace60),
// png_handle_bKGD (0x005ad3b0), png_handle_hIST (0x005ad860),
// png_handle_pHYs (0x005adcb0), png_handle_oFFs (0x005ae070),
// png_handle_tIME (0x005ae970): the ancillary chunks of those names. Out of
//   place, duplicate or wrongly sized ones are skipped with a warning (a
//   missing IHDR is an error).
// png_handle_tEXt (0x005aed30): a keyword, a 0 byte and the text, kept in one
//   png_malloc block (the text points into it), added with png_set_text.
// png_handle_PLTE (0x005aaea0): the palette, in a png_zalloc block (3 bytes
//   per entry); its CRC result is ignored (the palette is used either way);
//   a tRNS read before it with more entries is cut to the palette size.
// png_handle_gAMA (0x005ab470): the file gamma, 100000 times the value; 0 is
//   ignored, and with sRGB anything but 45000 (a warning and a line on
//   stderr). png->gamma gets the float, png_set_gAMA the double product
//   (x87: fild * 1e-5f, as the original); info_ptr is not checked for null
//   there (a crash in both).
// png_handle_unknown (0x005af300): any other chunk: a name with a non-letter
//   or an unknown critical chunk is an error, an ancillary one is skipped.
//
// Quirks kept: after png_error (which never returns) the code goes on as if
// it had (IEND: `if (info_ptr == NULL) return;`, the others: the length
// checks); bKGD reads the palette entry of the index without a range check;
// tIME's png_time on the stack has an uninitialized padding byte, which
// png_set_tIME copies into info_ptr->mod_time[7] (ours: 0; the tests leave
// that byte out); IHDR has no "palette with more than 8 bits" check, so
// 16-bit palette images pass (later libpng versions reject them).

#include "game/globals.h"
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

using ChunkHandlerFn = void(__cdecl*)(PngStruct* png, PngInfo* info, std::uint32_t length);
using SetTextFn = void(__cdecl*)(PngStruct* png, PngInfo* info, PngText* text, std::int32_t count);

void __cdecl png_handle_IHDR(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_IEND(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_sBIT(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_tRNS(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_bKGD(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_hIST(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_pHYs(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_oFFs(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_tIME(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_tEXt(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_unknown(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_PLTE(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_gAMA(PngStruct* png, PngInfo* info, std::uint32_t length);

S3RE_HOOK(0x005aab20, png_handle_IHDR, decltype(&png_handle_IHDR), Original_png_handle_IHDR, png_handle_IHDR);
S3RE_HOOK(0x005ab300, png_handle_IEND, decltype(&png_handle_IEND), Original_png_handle_IEND, png_handle_IEND);
S3RE_HOOK(0x005ab8b0, png_handle_sBIT, decltype(&png_handle_sBIT), Original_png_handle_sBIT, png_handle_sBIT);
S3RE_HOOK(0x005ace60, png_handle_tRNS, decltype(&png_handle_tRNS), Original_png_handle_tRNS, png_handle_tRNS);
S3RE_HOOK(0x005ad3b0, png_handle_bKGD, decltype(&png_handle_bKGD), Original_png_handle_bKGD, png_handle_bKGD);
S3RE_HOOK(0x005ad860, png_handle_hIST, decltype(&png_handle_hIST), Original_png_handle_hIST, png_handle_hIST);
S3RE_HOOK(0x005adcb0, png_handle_pHYs, decltype(&png_handle_pHYs), Original_png_handle_pHYs, png_handle_pHYs);
S3RE_HOOK(0x005ae070, png_handle_oFFs, decltype(&png_handle_oFFs), Original_png_handle_oFFs, png_handle_oFFs);
S3RE_HOOK(0x005ae970, png_handle_tIME, decltype(&png_handle_tIME), Original_png_handle_tIME, png_handle_tIME);
S3RE_HOOK(0x005aed30, png_handle_tEXt, decltype(&png_handle_tEXt), Original_png_handle_tEXt, png_handle_tEXt);
S3RE_HOOK(0x005af300, png_handle_unknown, decltype(&png_handle_unknown), Original_png_handle_unknown, png_handle_unknown);
S3RE_HOOK(0x005aaea0, png_handle_PLTE, decltype(&png_handle_PLTE), Original_png_handle_PLTE, png_handle_PLTE);
S3RE_HOOK(0x005ab470, png_handle_gAMA, decltype(&png_handle_gAMA), Original_png_handle_gAMA, png_handle_gAMA);

namespace {

using SetPhysFn = void(__cdecl*)(PngStruct* png, PngInfo* info, std::uint32_t x, std::uint32_t y, std::int32_t unit);

constexpr std::uintptr_t kPngCrcFinish = 0x005aa930;
constexpr std::uintptr_t kPngCrcRead = 0x005aa900;
constexpr std::uintptr_t kPngSetIhdr = 0x005b1660;
constexpr std::uintptr_t kPngSetSbit = 0x005b18f0;
constexpr std::uintptr_t kPngSetTrns = 0x005b1ae0;
constexpr std::uintptr_t kPngSetBkgd = 0x005b1550;
constexpr std::uintptr_t kPngSetHist = 0x005b1630;
constexpr std::uintptr_t kPngSetPhys = 0x005b1890;
constexpr std::uintptr_t kPngSetOffs = 0x005b1720;
constexpr std::uintptr_t kPngSetTime = 0x005b1ab0;
constexpr std::uintptr_t kPngSetText = 0x005b19a0;
constexpr std::uintptr_t kPngSetPlte = 0x005b18c0;
constexpr std::uintptr_t kPngZalloc = 0x005a4e30;
constexpr std::uintptr_t kPngSetGama = 0x005b1600;
constexpr std::uint32_t kSrgbGamma = 45000;  // 1.0.2 accepts exactly 45000 (0.45) with sRGB, not 45455
constexpr std::uint32_t kPngFlagFreePalette = 0x1000;

constexpr std::uint32_t kIhdrLength = 13;
constexpr std::uint32_t kPhysLength = 9;   // pHYs and oFFs: two 32-bit values and a unit
constexpr std::uint32_t kTimeLength = 7;
constexpr std::uint32_t kMaxDimension = 0x7fffffff;
constexpr std::uint32_t kInterlaceLast = 2;  // PNG_INTERLACE_LAST

void Error(PngStruct* png, const char* message) {
    S3RE_CALL(calls::kPngError, png_error)(png, message);
}

void Warning(PngStruct* png, const char* message) {
    S3RE_CALL(calls::kPngWarning, png_warning)(png, message);
}

// png_crc_finish: skips the rest of the chunk and checks its CRC; true when
// the CRC was wrong (and only warned about).
bool CrcFinish(PngStruct* png, std::uint32_t skip) {
    return S3RE_CALL(kPngCrcFinish, png_crc_finish)(png, skip) != 0;
}

void CrcRead(PngStruct* png, std::uint8_t* buffer, std::uint32_t length) {
    S3RE_CALL(kPngCrcRead, png_crc_read)(png, buffer, length);
}

// A warning and the chunk skipped.
void SkipChunk(PngStruct* png, std::uint32_t length, const char* message) {
    Warning(png, message);
    CrcFinish(png, length);
}

std::uint32_t Uint32(const std::uint8_t* b) {  // png_get_uint_32, inlined
    return (((((static_cast<std::uint32_t>(b[0]) << 8) + b[1]) << 8) + b[2]) << 8) + b[3];
}

std::uint16_t Uint16(const std::uint8_t* b) {  // png_get_uint_16, inlined
    return static_cast<std::uint16_t>((b[0] << 8) + b[1]);
}

bool HasInfo(const PngInfo* info, std::uint32_t valid) {
    return info != nullptr && (info->valid & valid) != 0;
}

// pHYs and oFFs: two 32-bit values and a unit byte.
void HandleTwoValues(PngStruct* png, PngInfo* info, std::uint32_t length, std::uint32_t valid, const char* missingIhdr,
                     const char* afterIdat, const char* duplicate, const char* badLength, SetPhysFn setter) {
    if ((png->mode & kPngHaveIhdr) == 0) {
        Error(png, missingIhdr);
    } else if ((png->mode & kPngHaveIdat) != 0) {
        SkipChunk(png, length, afterIdat);
        return;
    } else if (HasInfo(info, valid)) {
        SkipChunk(png, length, duplicate);
        return;
    }
    if (length != kPhysLength) {
        SkipChunk(png, length, badLength);
        return;
    }
    std::uint8_t buf[kPhysLength];
    CrcRead(png, buf, kPhysLength);
    if (CrcFinish(png, 0)) {
        return;
    }
    setter(png, info, Uint32(buf), Uint32(buf + 4), buf[8]);
}

}  // namespace

// Purpose: Reads the image header (size, bit depth, colour type, interlacing).
void __cdecl png_handle_IHDR(PngStruct* png, PngInfo* info, std::uint32_t length) {
    namespace t = game::texts;
    if (png->mode != 0) {  // PNG_BEFORE_IHDR
        Error(png, t::kPngOutOfPlaceIhdr);
    }
    if (length != kIhdrLength) {
        Error(png, t::kPngInvalidIhdrChunk);
    }
    png->mode |= kPngHaveIhdr;

    std::uint8_t buf[kIhdrLength];
    CrcRead(png, buf, kIhdrLength);
    CrcFinish(png, 0);

    const std::uint32_t width = Uint32(buf);
    const std::uint32_t height = Uint32(buf + 4);
    const std::int32_t bitDepth = buf[8];
    const std::int32_t colorType = buf[9];
    const std::int32_t compression = buf[10];
    const std::int32_t filter = buf[11];
    const std::int32_t interlace = buf[12];

    if (width == 0 || width > kMaxDimension || height == 0 || height > kMaxDimension) {
        Error(png, t::kPngInvalidImageSize);
    }
    if (bitDepth != 1 && bitDepth != 2 && bitDepth != 4 && bitDepth != 8 && bitDepth != 16) {
        Error(png, t::kPngInvalidBitDepth);
    }
    if (colorType == 1 || colorType == 5 || colorType > 6) {
        Error(png, t::kPngInvalidColorType);
    }
    // (Unlike later libpng versions, 16-bit palette images pass.)
    if ((colorType == static_cast<std::int32_t>(kPngColorTypeRgb) ||
         colorType == static_cast<std::int32_t>(kPngColorTypeGrayAlpha) ||
         colorType == static_cast<std::int32_t>(kPngColorTypeRgbAlpha)) &&
        bitDepth < 8) {
        Error(png, t::kPngInvalidColorDepth);
    }
    if (interlace >= static_cast<std::int32_t>(kInterlaceLast)) {
        Error(png, t::kPngUnknownInterlace);
    }
    if (compression != 0) {
        Error(png, t::kPngUnknownCompression);
    }
    if (filter != 0) {
        Error(png, t::kPngUnknownFilter);
    }

    png->width = width;
    png->height = height;
    png->bit_depth = static_cast<std::uint8_t>(bitDepth);
    png->interlaced = static_cast<std::uint8_t>(interlace);
    png->color_type = static_cast<std::uint8_t>(colorType);
    switch (png->color_type) {
        case kPngColorTypeGray:
        case kPngColorTypePalette: png->channels = 1; break;
        case kPngColorTypeRgb: png->channels = 3; break;
        case kPngColorTypeGrayAlpha: png->channels = 2; break;
        case kPngColorTypeRgbAlpha: png->channels = 4; break;
        default: break;  // (only after png_error)
    }
    png->pixel_depth = static_cast<std::uint8_t>(png->bit_depth * png->channels);
    png->rowbytes = (png->width * png->pixel_depth + 7) >> 3;
    S3RE_CALL(kPngSetIhdr, png_set_IHDR)(png, info, width, height, bitDepth, colorType, interlace, compression, filter);
}

// Purpose: The end of the PNG file.
void __cdecl png_handle_IEND(PngStruct* png, PngInfo* info, std::uint32_t length) {
    if ((png->mode & kPngHaveIhdr) == 0 || (png->mode & kPngHaveIdat) == 0) {
        Error(png, game::texts::kPngNoImageInFile);
        if (info == nullptr) {  // (quiets a compiler warning in libpng)
            return;
        }
    }
    png->mode |= kPngAfterIdat | kPngHaveIend;
    if (length != 0) {
        Warning(png, game::texts::kPngIncorrectIendLength);
    }
    CrcFinish(png, length);
}

// Purpose: The significant bits per channel.
void __cdecl png_handle_sBIT(PngStruct* png, PngInfo* info, std::uint32_t length) {
    namespace t = game::texts;
    std::uint8_t buf[4] = {0, 0, 0, 0};
    if ((png->mode & kPngHaveIhdr) == 0) {
        Error(png, t::kPngSbitMissingIhdr);
    } else if ((png->mode & kPngHaveIdat) != 0) {
        SkipChunk(png, length, t::kPngSbitAfterIdat);
        return;
    } else if ((png->mode & kPngHavePlte) != 0) {
        Warning(png, t::kPngSbitOutOfPlace);  // should be an error, but can be coped with
    } else if (HasInfo(info, kPngInfoSbit)) {
        SkipChunk(png, length, t::kPngSbitDuplicate);
        return;
    }
    const std::uint32_t trueLength = png->color_type == kPngColorTypePalette ? 3 : png->channels;
    if (length != trueLength) {
        SkipChunk(png, length, t::kPngSbitLength);
        return;
    }
    CrcRead(png, buf, trueLength);
    if (CrcFinish(png, 0)) {
        return;
    }
    if ((png->color_type & kPngColorMaskColor) != 0) {
        png->sig_bit.red = buf[0];
        png->sig_bit.green = buf[1];
        png->sig_bit.blue = buf[2];
        png->sig_bit.alpha = buf[3];
    } else {
        png->sig_bit.gray = buf[0];
        png->sig_bit.alpha = buf[1];
    }
    S3RE_CALL(kPngSetSbit, png_set_sBIT)(png, info, &png->sig_bit);
}

// Purpose: Transparency: alpha values of palette entries, or the one
// transparent grey / RGB colour.
void __cdecl png_handle_tRNS(PngStruct* png, PngInfo* info, std::uint32_t length) {
    namespace t = game::texts;
    if ((png->mode & kPngHaveIhdr) == 0) {
        Error(png, t::kPngTrnsMissingIhdr);
    } else if ((png->mode & kPngHaveIdat) != 0) {
        SkipChunk(png, length, t::kPngTrnsAfterIdat);
        return;
    } else if (HasInfo(info, kPngInfoTrns)) {
        SkipChunk(png, length, t::kPngTrnsDuplicate);
        return;
    }

    if (png->color_type == kPngColorTypePalette) {
        if ((png->mode & kPngHavePlte) == 0) {
            Warning(png, t::kPngTrnsMissingPlte);  // should be an error, but can be coped with
        } else if (length > png->num_palette) {
            SkipChunk(png, length, t::kPngTrnsLength);
            return;
        }
        if (length == 0) {
            SkipChunk(png, length, t::kPngTrnsZeroLength);
            return;
        }
        png->trans = static_cast<std::uint8_t*>(S3RE_CALL(calls::kPngMalloc, png_malloc)(png, length));
        png->flags |= kPngFlagFreeTrans;
        CrcRead(png, png->trans, length);
        png->num_trans = static_cast<std::uint16_t>(length);
    } else if (png->color_type == kPngColorTypeRgb) {
        std::uint8_t buf[6];
        if (length != 6) {
            SkipChunk(png, length, t::kPngTrnsLength);
            return;
        }
        CrcRead(png, buf, length);
        png->num_trans = 1;
        png->trans_values.red = Uint16(buf);
        png->trans_values.green = Uint16(buf + 2);
        png->trans_values.blue = Uint16(buf + 4);
    } else if (png->color_type == kPngColorTypeGray) {
        std::uint8_t buf[6];
        if (length != 2) {
            SkipChunk(png, length, t::kPngTrnsLength);
            return;
        }
        CrcRead(png, buf, 2);
        png->num_trans = 1;
        png->trans_values.gray = Uint16(buf);
    } else {
        SkipChunk(png, length, t::kPngTrnsWithAlpha);
        return;
    }

    if (CrcFinish(png, 0)) {
        return;
    }
    S3RE_CALL(kPngSetTrns, png_set_tRNS)(png, info, png->trans, png->num_trans, &png->trans_values);
}

// Purpose: The suggested background colour.
void __cdecl png_handle_bKGD(PngStruct* png, PngInfo* info, std::uint32_t length) {
    namespace t = game::texts;
    if ((png->mode & kPngHaveIhdr) == 0) {
        Error(png, t::kPngBkgdMissingIhdr);
    } else if ((png->mode & kPngHaveIdat) != 0) {
        SkipChunk(png, length, t::kPngBkgdAfterIdat);
        return;
    } else if (png->color_type == kPngColorTypePalette && (png->mode & kPngHavePlte) == 0) {
        SkipChunk(png, length, t::kPngBkgdMissingPlte);
        return;
    } else if (HasInfo(info, kPngInfoBkgd)) {
        SkipChunk(png, length, t::kPngBkgdDuplicate);
        return;
    }
    std::uint32_t trueLength;
    if (png->color_type == kPngColorTypePalette) {
        trueLength = 1;
    } else if ((png->color_type & kPngColorMaskColor) != 0) {
        trueLength = 6;
    } else {
        trueLength = 2;
    }
    if (length != trueLength) {
        SkipChunk(png, length, t::kPngBkgdLength);
        return;
    }
    std::uint8_t buf[6];
    CrcRead(png, buf, trueLength);
    if (CrcFinish(png, 0)) {
        return;
    }
    PngColor16& bg = png->background;
    if (png->color_type == kPngColorTypePalette) {
        bg.index = buf[0];
        const PngColor& entry = png->palette[buf[0]];  // (no range check)
        bg.red = entry.red;
        bg.green = entry.green;
        bg.blue = entry.blue;
    } else if ((png->color_type & kPngColorMaskColor) == 0) {
        bg.red = bg.green = bg.blue = bg.gray = Uint16(buf);
    } else {
        bg.red = Uint16(buf);
        bg.green = Uint16(buf + 2);
        bg.blue = Uint16(buf + 4);
    }
    S3RE_CALL(kPngSetBkgd, png_set_bKGD)(png, info, &png->background);
}

// Purpose: The palette histogram (how often each entry is used).
void __cdecl png_handle_hIST(PngStruct* png, PngInfo* info, std::uint32_t length) {
    namespace t = game::texts;
    if ((png->mode & kPngHaveIhdr) == 0) {
        Error(png, t::kPngHistMissingIhdr);
    } else if ((png->mode & kPngHaveIdat) != 0) {
        SkipChunk(png, length, t::kPngHistAfterIdat);
        return;
    } else if ((png->mode & kPngHavePlte) == 0) {
        SkipChunk(png, length, t::kPngHistMissingPlte);
        return;
    } else if (HasInfo(info, kPngInfoHist)) {
        SkipChunk(png, length, t::kPngHistDuplicate);
        return;
    }
    if (length != 2u * png->num_palette) {
        SkipChunk(png, length, t::kPngHistLength);
        return;
    }
    const std::int32_t count = static_cast<std::int32_t>(length) / 2;
    png->hist = static_cast<std::uint16_t*>(
        S3RE_CALL(calls::kPngMalloc, png_malloc)(png, static_cast<std::uint32_t>(count * 2)));
    png->flags |= kPngFlagFreeHist;
    for (std::int32_t i = 0; i < count; ++i) {
        std::uint8_t buf[2];
        CrcRead(png, buf, 2);
        png->hist[i] = Uint16(buf);
    }
    if (CrcFinish(png, 0)) {
        return;
    }
    S3RE_CALL(kPngSetHist, png_set_hIST)(png, info, png->hist);
}

// Purpose: The physical pixel size (pixels per unit).
void __cdecl png_handle_pHYs(PngStruct* png, PngInfo* info, std::uint32_t length) {
    namespace t = game::texts;
    HandleTwoValues(png, info, length, kPngInfoPhys, t::kPngPhysMissingIhdr, t::kPngPhysAfterIdat, t::kPngPhysDuplicate,
                    t::kPngPhysLength, S3RE_CALL(kPngSetPhys, png_set_pHYs));
}

// Purpose: The image's offset on a page.
void __cdecl png_handle_oFFs(PngStruct* png, PngInfo* info, std::uint32_t length) {
    namespace t = game::texts;
    HandleTwoValues(png, info, length, kPngInfoOffs, t::kPngOffsMissingIhdr, t::kPngOffsAfterIdat, t::kPngOffsDuplicate,
                    t::kPngOffsLength, S3RE_CALL(kPngSetOffs, png_set_oFFs));
}

// Purpose: The last modification time.
void __cdecl png_handle_tIME(PngStruct* png, PngInfo* info, std::uint32_t length) {
    namespace t = game::texts;
    if ((png->mode & kPngHaveIhdr) == 0) {
        Error(png, t::kPngTimeOutOfPlace);
    } else if (HasInfo(info, kPngInfoTime)) {
        SkipChunk(png, length, t::kPngTimeDuplicate);
        return;
    }
    if ((png->mode & kPngHaveIdat) != 0) {
        png->mode |= kPngAfterIdat;
    }
    if (length != kTimeLength) {
        SkipChunk(png, length, t::kPngTimeLength);
        return;
    }
    std::uint8_t buf[kTimeLength];
    CrcRead(png, buf, kTimeLength);
    if (CrcFinish(png, 0)) {
        return;
    }
    PngTime modTime{};  // (the padding byte: garbage in the original)
    modTime.second = buf[6];
    modTime.minute = buf[5];
    modTime.hour = buf[4];
    modTime.day = buf[3];
    modTime.month = buf[2];
    modTime.year = Uint16(buf);
    S3RE_CALL(kPngSetTime, png_set_tIME)(png, info, &modTime);
}

// Purpose: The palette.
void __cdecl png_handle_PLTE(PngStruct* png, PngInfo* info, std::uint32_t length) {
    namespace t = game::texts;
    if ((png->mode & kPngHaveIhdr) == 0) {
        Error(png, t::kPngPlteMissingIhdr);
    } else if ((png->mode & kPngHaveIdat) != 0) {
        SkipChunk(png, length, t::kPngPlteAfterIdat);
        return;
    } else if ((png->mode & kPngHavePlte) != 0) {
        Error(png, t::kPngPlteDuplicate);
    }
    png->mode |= kPngHavePlte;
    if (length % 3 != 0) {
        if (png->color_type != kPngColorTypePalette) {
            SkipChunk(png, length, t::kPngInvalidPalette);
            return;
        }
        Error(png, t::kPngInvalidPalette);
    }
    const std::int32_t count = static_cast<std::int32_t>(length) / 3;
    auto* const palette =
        static_cast<PngColor*>(S3RE_CALL(kPngZalloc, png_zalloc)(png, static_cast<std::uint32_t>(count), 3));
    png->flags |= kPngFlagFreePalette;
    for (std::int32_t i = 0; i < count; ++i) {
        std::uint8_t buf[3];
        CrcRead(png, buf, 3);
        palette[i].red = buf[0];
        palette[i].green = buf[1];
        palette[i].blue = buf[2];
    }
    CrcFinish(png, 0);  // (a CRC error that only warns still uses the palette)
    png->palette = palette;
    png->num_palette = static_cast<std::uint16_t>(count);
    S3RE_CALL(kPngSetPlte, png_set_PLTE)(png, info, palette, count);
    if (png->color_type == kPngColorTypePalette && HasInfo(info, kPngInfoTrns) && png->num_trans > png->num_palette) {
        Warning(png, t::kPngTruncatingTrns);
        png->num_trans = png->num_palette;
    }
}

// Purpose: The image's gamma.
void __cdecl png_handle_gAMA(PngStruct* png, PngInfo* info, std::uint32_t length) {
    namespace t = game::texts;
    if ((png->mode & kPngHaveIhdr) == 0) {
        Error(png, t::kPngGamaMissingIhdr);
    } else if ((png->mode & kPngHaveIdat) != 0) {
        SkipChunk(png, length, t::kPngGamaAfterIdat);
        return;
    } else if ((png->mode & kPngHavePlte) != 0) {
        Warning(png, t::kPngGamaOutOfPlace);  // should be an error, but can be coped with
    } else if (HasInfo(info, kPngInfoGama) && (info->valid & kPngInfoSrgb) == 0) {
        SkipChunk(png, length, t::kPngGamaDuplicate);
        return;
    }
    if (length != 4) {
        SkipChunk(png, length, t::kPngGamaLength);
        return;
    }
    std::uint8_t buf[4];
    CrcRead(png, buf, 4);
    if (CrcFinish(png, 0)) {
        return;
    }
    const std::uint32_t igamma = Uint32(buf);
    if (igamma == 0) {
        return;
    }
    if ((info->valid & kPngInfoSrgb) != 0 && igamma != kSrgbGamma) {  // (info not checked for null)
        Warning(png, t::kPngGamaWithSrgb);
        S3RE_CALL(calls::kFprintf, msvc6::HostCrt_Fprintf)(&game::g_crtStderr, t::kPngGamaPrint,
                                                                                igamma);
        return;
    }
    const double fileGamma = static_cast<double>(igamma) * static_cast<double>(game::g_pngGammaScale.get());
    png->gamma = static_cast<float>(fileGamma);
    S3RE_CALL(kPngSetGama, png_set_gAMA)(png, info, fileGamma);
}

// Purpose: A text chunk (keyword and text).
void __cdecl png_handle_tEXt(PngStruct* png, PngInfo* info, std::uint32_t length) {
    if ((png->mode & kPngHaveIhdr) == 0) {
        Error(png, game::texts::kPngTextMissingIhdr);
    }
    if ((png->mode & kPngHaveIdat) != 0) {
        png->mode |= kPngAfterIdat;
    }
    const auto malloc = S3RE_CALL(calls::kPngMalloc, png_malloc);
    const auto free = S3RE_CALL(calls::kPngFree, game::png_free);
    void* const block = malloc(png, length + 1);  // read as bytes, used as text
    CrcRead(png, static_cast<std::uint8_t*>(block), length);
    auto* const key = static_cast<char*>(block);
    if (CrcFinish(png, 0)) {
        free(png, key);
        return;
    }
    key[length] = 0;
    char* text = key;
    while (*text != 0) {  // the end of the keyword
        ++text;
    }
    if (text != key + length) {
        ++text;
    }
    auto* const entry = static_cast<PngText*>(malloc(png, sizeof(PngText)));
    entry->compression = kPngTextCompressionNone;
    entry->key = key;
    entry->text = text;
    S3RE_CALL(kPngSetText, png_set_text)(png, info, entry, 1);
    free(png, entry);
}

namespace {

bool NotALetter(std::uint8_t c) {  // libpng's isnonalpha: also the six bytes between Z and a pass
    return c < 41 || c > 122 || (c > 90 && c < 97);
}

}  // namespace

// Purpose: A chunk the decoder doesn't know: skipped if ancillary.
void __cdecl png_handle_unknown(PngStruct* png, PngInfo* info, std::uint32_t length) {
    const std::uint8_t* name = png->chunk_name;
    if (NotALetter(name[0]) || NotALetter(name[1]) || NotALetter(name[2]) || NotALetter(name[3])) {
        S3RE_CALL(calls::kPngChunkError, png_chunk_error)(png, game::texts::kPngInvalidChunkType);
    }
    if ((name[0] & kPngChunkAncillary) == 0) {
        S3RE_CALL(calls::kPngChunkError, png_chunk_error)(png, game::texts::kPngUnknownCriticalChunk);
        if (info == nullptr) {  // (quiets a compiler warning in libpng)
            return;
        }
    }
    if ((png->mode & kPngHaveIdat) != 0) {
        png->mode |= kPngAfterIdat;
    }
    CrcFinish(png, length);
}

// png_set.cpp
void __cdecl png_set_text(PngStruct* png, PngInfo* info, PngText* text, std::int32_t count);
extern SetTextFn Original_png_set_text;

}  // namespace s3re::thirdparty

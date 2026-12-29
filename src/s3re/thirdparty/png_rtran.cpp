// libpng 1.0.2's png_do_read_transformations (pngrtran.c), statically linked
// into S3.EXE (re/picture_code.md). cdecl (png_ptr).
//
// png_do_read_transformations (0x005a6c30): runs the transformations set in
//   png->transformations (+0x68) on the row just unfiltered (row_buf + 1,
//   described by row_info +0xf8), in libpng's order: expand (palette or
//   grey / RGB with tRNS), strip alpha, gray to RGB (before the background
//   unless flag 0x20000), background (with tRNS or alpha), gamma (not with
//   a background over transparency, not for palette images), strip 16
//   (png_do_chop, inlined: the high byte of each sample), dither (a row of
//   0 bytes afterwards is an error), invert mono, unshift, unpack, BGR,
//   packswap, gray to RGB (after the background), filler, invert alpha,
//   swap alpha, swap bytes, the user transform callback (+0x54). A null
//   row_buf is an error ("NULL row buffer for row %ld, pass %d").
// png_do_gamma (0x005a8900): (row_info, row, gamma_table, gamma_16_table,
//   gamma_shift): with the table for the depth set, every sample but alpha
//   through the table: 2-bit grey (each 2-bit sample spread to 8 bits as the
//   index), 4-bit grey, 8 bits directly, 16 bits as
//   gamma_16_table[low byte >> shift][high byte]. Kept: 2-bit grey rows go on
//   to the 4/8/16-bit checks (none match); RGB, RGBA and grey-alpha rows of
//   any depth but 8 take the 16-bit path (with only the 8-bit table set:
//   a null 16-bit table is read, as in the original).

#include "game/call.h"
#include "game/texts.h"
#include "hooks.h"
#include "thirdparty/png_calls.h"
#include "thirdparty/png_struct.h"
#include "msvc6/format.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::msvc6

namespace s3re::thirdparty {

void __cdecl png_do_read_transformations(PngStruct* png);
void __cdecl png_do_gamma(PngRowInfo* info, std::uint8_t* row, std::uint8_t* gammaTable, std::uint16_t** gamma16Table,
                          std::int32_t gammaShift);

using GammaRowFn = decltype(&png_do_gamma);
S3RE_HOOK(0x005a8900, png_do_gamma, GammaRowFn, Original_png_do_gamma, png_do_gamma);
using PngRowFn = decltype(&png_do_read_transformations);
S3RE_HOOK(0x005a6c30, png_do_read_transformations, PngRowFn, Original_png_do_read_transformations,
          png_do_read_transformations);

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kDoExpandPalette = S3RE_CODE(0x005a8cf0, png_do_expand_palette);
S3RE_CODE_CONSTANT std::uintptr_t kDoExpand = S3RE_CODE(0x005a8f20, png_do_expand);
S3RE_CODE_CONSTANT std::uintptr_t kDoStripFiller = S3RE_CODE(0x005a5f10, png_do_strip_filler);
S3RE_CODE_CONSTANT std::uintptr_t kDoGrayToRgb = S3RE_CODE(0x005a77b0, png_do_gray_to_rgb);
S3RE_CODE_CONSTANT std::uintptr_t kDoBackground = S3RE_CODE(0x005a7900, png_do_background);
S3RE_CODE_CONSTANT std::uintptr_t kDoGamma = S3RE_CODE(0x005a8900, png_do_gamma);
S3RE_CODE_CONSTANT std::uintptr_t kDoDither = S3RE_CODE(0x005a92b0, png_do_dither);
S3RE_CODE_CONSTANT std::uintptr_t kDoInvert = S3RE_CODE(0x005a5e60, png_do_invert);
S3RE_CODE_CONSTANT std::uintptr_t kDoUnshift = S3RE_CODE(0x005a7160, png_do_unshift);
S3RE_CODE_CONSTANT std::uintptr_t kDoUnpack = S3RE_CODE(0x005a7030, png_do_unpack);
S3RE_CODE_CONSTANT std::uintptr_t kDoBgr = S3RE_CODE(0x005a6120, png_do_bgr);
S3RE_CODE_CONSTANT std::uintptr_t kDoPackswap = S3RE_CODE(0x005a5ec0, png_do_packswap);
S3RE_CODE_CONSTANT std::uintptr_t kDoReadFiller = S3RE_CODE(0x005a7550, png_do_read_filler);
S3RE_CODE_CONSTANT std::uintptr_t kDoInvertAlpha = S3RE_CODE(0x005a7440, png_do_read_invert_alpha);
S3RE_CODE_CONSTANT std::uintptr_t kDoSwapAlpha = S3RE_CODE(0x005a7340, png_do_read_swap_alpha);
S3RE_CODE_CONSTANT std::uintptr_t kDoSwap = S3RE_CODE(0x005a5e90, png_do_swap);

// png_struct.transformations bits not in png_struct.h.
constexpr std::uint32_t kPngSwapBytes = 0x0010;
constexpr std::uint32_t kPngInvertMono = 0x0020;
constexpr std::uint32_t kPngDither = 0x0040;
constexpr std::uint32_t kPngBackground = 0x0080;
constexpr std::uint32_t kPngShift = 0x0008;
constexpr std::uint32_t kPngGamma = 0x2000;
constexpr std::uint32_t kPngSwapAlpha = 0x20000;
constexpr std::uint32_t kPngStripAlpha = 0x40000;      // (flag bits, not offsets: raw-ok)
constexpr std::uint32_t kPngInvertAlpha = 0x80000;     // raw-ok
constexpr std::uint32_t kPngUserTransform = 0x100000;  // raw-ok
constexpr std::uint32_t kPngFlagBackgroundIsGray = 0x20000;  // gray to RGB after the background
constexpr std::uint32_t kStripFillerAfter = 0x80;            // png_do_strip_filler's flags argument
constexpr std::uint8_t kSixteenBits = 16;

// png_do_chop: 16-bit samples to their high byte.
void Chop(PngRowInfo& info, std::uint8_t* row) {
    if (info.bit_depth != kSixteenBits) {
        return;
    }
    const std::uint8_t* sp = row;
    std::uint8_t* dp = row;
    for (std::uint32_t i = info.channels * info.width; i != 0; --i) {
        *dp++ = *sp;
        sp += 2;
    }
    info.bit_depth = 8;
    info.pixel_depth = static_cast<std::uint8_t>(info.channels << 3);
    info.rowbytes = info.channels * info.width;
}

}  // namespace

// Purpose: Gamma-corrects a row through the gamma tables (8-bit table for
// up to 8 bits per sample, 16-bit tables indexed by the low byte shifted).
void __cdecl png_do_gamma(PngRowInfo* info, std::uint8_t* row, std::uint8_t* gammaTable,
                          std::uint16_t** gamma16Table, std::int32_t gammaShift) {
    const std::uint8_t depth = info->bit_depth;
    std::uint32_t width = info->width;
    if (!((depth <= 8 && gammaTable != nullptr) || (depth == 16 && gamma16Table != nullptr))) {
        return;
    }
    const std::uint32_t shift = static_cast<std::uint32_t>(gammaShift) & 31;  // (x86 shift count)
    // A 16-bit sample through the 16-bit tables: the high byte first in the
    // row; the low byte is written first.
    const auto gamma16 = [&](std::uint8_t* sample) {
        const std::uint16_t v = gamma16Table[sample[1] >> shift][sample[0]];
        sample[1] = static_cast<std::uint8_t>(v);
        sample[0] = static_cast<std::uint8_t>(v >> 8);
    };
    const auto g = [gammaTable](std::uint32_t index) { return static_cast<std::uint32_t>(gammaTable[index]); };
    std::uint8_t* sp = row;
    switch (info->color_type) {
        case kPngColorTypeGray:
            // (The byte loops count (width + 3) / 4 and (width + 1) / 2 bytes,
            // as do-while loops: the counts wrap for widths near 2^32.)
            if (depth == 2 && width != 0) {
                std::uint32_t bytes = (width + 3) >> 2;  // four pixels a byte
                do {
                    const std::uint32_t a = *sp & 0xc0, b = *sp & 0x30, c = *sp & 0x0c, d = *sp & 0x03;
                    *sp = static_cast<std::uint8_t>((g(a | (a >> 2) | (a >> 4) | (a >> 6)) & 0xc0) |
                                                    ((g((b << 2) | b | (b >> 2) | (b >> 4)) >> 2) & 0x30) |
                                                    ((g((c << 4) | (c << 2) | c | (c >> 2)) >> 4) & 0x0c) |
                                                    (g((d << 6) | (d << 4) | (d << 2) | d) >> 6));
                    ++sp;
                } while (--bytes != 0);
            }
            if (info->bit_depth == 4) {
                if (width != 0) {
                    std::uint32_t bytes = (width + 1) >> 1;
                    do {
                        const std::uint32_t high = *sp & 0xf0, low = *sp & 0x0f;
                        *sp = static_cast<std::uint8_t>((g(high | (high >> 4)) & 0xf0) | (g((low << 4) | low) >> 4));
                        ++sp;
                    } while (--bytes != 0);
                }
            } else if (info->bit_depth == 8) {
                for (; width != 0; --width, ++sp) {
                    *sp = gammaTable[*sp];
                }
            } else if (info->bit_depth == 16) {
                for (; width != 0; --width, sp += 2) {
                    gamma16(sp);
                }
            }
            break;
        case kPngColorTypeRgb:
            for (; width != 0; --width) {
                if (depth == 8) {
                    sp[0] = gammaTable[sp[0]];
                    sp[1] = gammaTable[sp[1]];
                    sp[2] = gammaTable[sp[2]];
                    sp += 3;
                } else {  // (any other depth: the 16-bit tables)
                    gamma16(sp);
                    gamma16(sp + 2);
                    gamma16(sp + 4);
                    sp += 6;
                }
            }
            break;
        case kPngColorTypeRgbAlpha:  // the alpha sample untouched
            for (; width != 0; --width) {
                if (depth == 8) {
                    sp[0] = gammaTable[sp[0]];
                    sp[1] = gammaTable[sp[1]];
                    sp[2] = gammaTable[sp[2]];
                    sp += 4;
                } else {
                    gamma16(sp);
                    gamma16(sp + 2);
                    gamma16(sp + 4);
                    sp += 8;
                }
            }
            break;
        case kPngColorTypeGrayAlpha:
            for (; width != 0; --width) {
                if (depth == 8) {
                    *sp = gammaTable[*sp];
                    sp += 2;
                } else {
                    gamma16(sp);
                    sp += 4;
                }
            }
            break;
        default: break;
    }
}

// Purpose: Applies the requested transformations (expansion, gamma,
// background, packing, ...) to the row just read.
void __cdecl png_do_read_transformations(PngStruct* png) {
    if (png->row_buf == nullptr) {
        char message[52];
        msvc6::Sprintf(message, game::texts::kPngNullRowBuffer, png->row_number,
                                                              static_cast<std::int32_t>(png->pass));
        S3RE_CALL(calls::kPngError, png_error)(png, message);
    }
    PngRowInfo* const info = &png->row_info;
    const auto row = [png] { return png->row_buf + 1; };
    const std::uint32_t t = png->transformations;
    // (The bits are re-read before each step in the original; nothing here
    // changes them.)
    if ((t & kPngExpand) != 0) {
        if (info->color_type == kPngColorTypePalette) {
            S3RE_CALL(kDoExpandPalette, png_do_expand_palette)(info, row(), png->palette,
                                                               static_cast<const std::uint8_t*>(png->trans),
                                                               static_cast<std::uint32_t>(png->num_trans));
        } else {
            S3RE_CALL(kDoExpand, png_do_expand)(
                info, row(), static_cast<const PngColor16*>(png->num_trans != 0 ? &png->trans_values : nullptr));
        }
    }
    if ((t & kPngStripAlpha) != 0) {
        S3RE_CALL(kDoStripFiller, png_do_strip_filler)(info, row(), kStripFillerAfter);
    }
    const bool grayFirst = (png->flags & kPngFlagBackgroundIsGray) == 0;
    if ((t & kPngGrayToRgb) != 0 && grayFirst) {
        S3RE_CALL(kDoGrayToRgb, png_do_gray_to_rgb)(info, row());
    }
    const bool transparency = png->num_trans != 0 || (png->color_type & kPngColorMaskAlpha) != 0;
    if ((t & kPngBackground) != 0 && transparency) {
        S3RE_CALL(kDoBackground, png_do_background)(
            info, row(), static_cast<const PngColor16*>(&png->trans_values),
            static_cast<const PngColor16*>(&png->background), static_cast<const PngColor16*>(&png->background_1),
            png->gamma_table, png->gamma_from_1, png->gamma_to_1, png->gamma_16_table, png->gamma_16_from_1,
            png->gamma_16_to_1, png->gamma_shift);
    }
    if ((t & kPngGamma) != 0 && ((t & kPngBackground) == 0 || !transparency) &&
        png->color_type != kPngColorTypePalette) {
        S3RE_CALL(kDoGamma, png_do_gamma)(info, row(), png->gamma_table, png->gamma_16_table, png->gamma_shift);
    }
    if ((t & kPngStrip16) != 0) {
        Chop(*info, row());
    }
    if ((t & kPngDither) != 0) {
        S3RE_CALL(kDoDither, png_do_dither)(info, row(), static_cast<const std::uint8_t*>(png->palette_lookup),
                                            static_cast<const std::uint8_t*>(png->dither_index));
        if (info->rowbytes == 0) {
            S3RE_CALL(calls::kPngError, png_error)(png, game::texts::kPngDitherRowbytesZero);
        }
    }
    if ((t & kPngInvertMono) != 0) {
        S3RE_CALL(kDoInvert, png_do_invert)(info, row());
    }
    if ((t & kPngShift) != 0) {
        S3RE_CALL(kDoUnshift, png_do_unshift)(info, row(), static_cast<const PngColor8*>(&png->shift));
    }
    if ((t & kPngPack) != 0) {
        S3RE_CALL(kDoUnpack, png_do_unpack)(info, row());
    }
    if ((t & kPngBgr) != 0) {
        S3RE_CALL(kDoBgr, png_do_bgr)(info, row());
    }
    if ((t & kPngPackswap) != 0) {
        S3RE_CALL(kDoPackswap, png_do_packswap)(info, row());
    }
    if ((t & kPngGrayToRgb) != 0 && !grayFirst) {
        S3RE_CALL(kDoGrayToRgb, png_do_gray_to_rgb)(info, row());
    }
    if ((t & kPngFiller) != 0) {
        S3RE_CALL(kDoReadFiller, png_do_read_filler)(info, row(), static_cast<std::uint32_t>(png->filler), png->flags);
    }
    if ((t & kPngInvertAlpha) != 0) {
        S3RE_CALL(kDoInvertAlpha, png_do_read_invert_alpha)(info, row());
    }
    if ((t & kPngSwapAlpha) != 0) {
        S3RE_CALL(kDoSwapAlpha, png_do_read_swap_alpha)(info, row());
    }
    if ((t & kPngSwapBytes) != 0) {
        S3RE_CALL(kDoSwap, png_do_swap)(info, row());
    }
    if ((t & kPngUserTransform) != 0 && png->read_user_transform_fn != nullptr) {
        png->read_user_transform_fn(png, info, row());
    }
}

}  // namespace s3re::thirdparty

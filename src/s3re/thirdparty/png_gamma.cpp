// libpng 1.0.2's gamma and background set-up (pngrtran.c):
// png_init_read_transformations and png_build_gamma_table, statically linked
// into S3.EXE (re/picture_code.md). Both cdecl (png_ptr).
//
// png_init_read_transformations (0x005a6220): called by png_read_start_row
//   0x5b01c0 before the first row. With PNG_BACKGROUND_EXPAND (0x100) the
//   background colour is expanded: for grey images the grey value is scaled
//   to 8 bits by the depth (1: *255, 2: *85, 4: *17; 16-bit multiplies) and
//   copied to red/green/blue (8 and 16 bits only copy); for palette images
//   red/green/blue come from palette[background.index], and with
//   PNG_INVERT_ALPHA (0x80000) but no PNG_EXPAND the tRNS bytes are inverted.
//   background_1 (+0x13a) = background (+0x130). With PNG_GAMMA (0x2000):
//   png_build_gamma_table, then with PNG_BACKGROUND (0x80) for palette
//   images the composited palette (trans 0: the background; partly
//   transparent: composited in linear light through gamma_to_1 / gamma_from_1;
//   the rest through gamma_table), for other images background and
//   background_1 gamma-corrected by pow(v / m, gs or g) * m + 0.5 with
//   m = 2^depth - 1 (a real division here); g and gs by
//   background_gamma_type (+0x128: 1 screen, 2 file, 3 unique with
//   background_gamma +0x12c, else 1.0). Without PNG_BACKGROUND palette
//   entries go through gamma_table. Without PNG_GAMMA but with
//   PNG_BACKGROUND, palette entries with tRNS are composited directly.
//   Last, PNG_SHIFT (0x8) on a palette image shifts the palette right by
//   8 - sBIT (0 if that is outside 0..8).
//
// png_build_gamma_table (0x005a93d0): builds the gamma lookup tables from
//   png->gamma (+0x154, the file's) and png->screen_gamma (+0x158).
//   Up to 8 bits per sample: gamma_table (+0x15c, 256 bytes) with
//   g = 1 / (gamma * screen_gamma); with PNG_BACKGROUND (0x80) also
//   gamma_to_1 (+0x164, g = 1 / gamma) and gamma_from_1 (+0x160,
//   g = 1 / screen_gamma). Each entry is (byte)_ftol(pow(i / 255, g) * 255 + 0.5).
//   16 bits: gamma_shift (+0x150) from the largest significant-bit count
//   (sBIT red/green/blue for colour types, grey otherwise): 16 - sig_bit
//   (0 without sBIT), at least 5 with PNG_16_TO_8 (0x400), else clamped to
//   0..8; num = 1 << (8 - shift) tables of 256 words at gamma_16_table
//   (+0x168). With 16-to-8 and no background the table is filled by
//   walking the 8-bit output values (pow((i + 0.5) / 256, 1 / g) times
//   num << 8 is the last input that maps to i, entries written as i | i << 8,
//   the rest 0xffff); otherwise entry [i][j] is
//   _ftol(pow((ig + j * 256) / 65535, g) * 65535 + 0.5) with
//   ig = (i * png_gamma_shift[shift]) >> 4. With PNG_BACKGROUND the same
//   for gamma_16_to_1 (+0x170) and gamma_16_from_1 (+0x16c).
//
// The game never sets PNG_GAMMA (its DoDecode asks for no gamma), so this
// is unreachable in the game (docs/todo/evidence.md).
//
// Evidence (t7): the in-process tests PngGamma_* below and the emulator
// specs png_build_gamma_table / png_init_read_transformations
// (specs/thirdparty.py). Found by them: none; found by reading the
// original: the gamma palette loop reads the tRNS alpha again for green
// and blue (fixed).
//
// Floating point (CLAUDE.md, decided 2026-11-24): the original's divisions
// by 255, 256 and 65535 are multiplications by the reciprocal constants
// (0x65c180, 0x65c198, 0x65c190; 1.0 / 255.0 etc. round to the same
// doubles), g is kept as a double ([esp+30h]). pow is S3.EXE's own x87 pow
// 0x621da0 (status platform; called through the address so the results
// stay bit-identical), and the conversion is the game's _ftol 0x61fe98
// (64-bit truncation, low dword kept).

#include "common/word_size.h"
#include "game/call.h"
#include "game/tables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "thirdparty/png_calls.h"
#include "thirdparty/png_struct.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <vector>

namespace s3re::msvc6 {
double __cdecl HostPowDoubles(double base, double exponent);  // msvc6/host_crt_float.cpp
}  // namespace s3re::msvc6

namespace s3re::thirdparty {

using game::g_pngGammaShift;

using PngBuildGammaTableFn = void(__cdecl*)(PngStruct* png);

void __cdecl png_build_gamma_table(PngStruct* png);
void __cdecl png_init_read_transformations(PngStruct* png);

S3RE_HOOK(0x005a93d0, png_build_gamma_table, decltype(&png_build_gamma_table), Original_png_build_gamma_table,
          png_build_gamma_table);
S3RE_HOOK(0x005a6220, png_init_read_transformations, decltype(&png_init_read_transformations), Original_png_init_read_transformations,
          png_init_read_transformations);

namespace {

#if !S3RE_64BIT()
S3RE_CODE_CONSTANT std::uintptr_t kPow = S3RE_CODE(0x00621da0, HostPow);  // the CRT's x87 pow (_CIpow: base in ST(1), exponent in ST(0))
S3RE_CODE_CONSTANT std::uintptr_t kFtol = S3RE_CODE(0x0061fe98, Crt_ftol);  // __ftol
#endif
constexpr std::uintptr_t kBuildGammaTable = 0x005a93d0;

constexpr std::uint32_t kPngShift = 0x0008;
constexpr std::uint32_t kPngBackground = 0x0080;
constexpr std::uint32_t kPngBackgroundExpand = 0x0100;
constexpr std::uint32_t kPngGamma = 0x2000;
constexpr std::uint32_t kPngInvertAlpha = 0x80000;  // raw-ok (a flag bit)

// background_gamma_type (png.h PNG_BACKGROUND_GAMMA_*).
constexpr std::uint8_t kBackgroundGammaScreen = 1;
constexpr std::uint8_t kBackgroundGammaFile = 2;
constexpr std::uint8_t kBackgroundGammaUnique = 3;

constexpr double kGammaThreshold = 0.05;  // PNG_GAMMA_THRESHOLD (0x65a1c0)
constexpr std::uint8_t kOpaque = 0xff;
constexpr std::uint32_t kPng16To8 = kPngStrip16;
constexpr std::int32_t kMinShift16To8 = 16 - 11;  // 16 - PNG_MAX_GAMMA_8
constexpr std::int32_t kMaxShift = 8;
constexpr std::uint32_t kEightBitEntries = 256;
constexpr std::uint32_t kSixteenBitRowBytes = 256 * sizeof(std::uint16_t);

constexpr double kInv255 = 1.0 / 255.0;      // 0x65c180
constexpr double kInv256 = 1.0 / 256.0;      // 0x65c198
constexpr double kInv65535 = 1.0 / 65535.0;  // 0x65c190

#if S3RE_64BIT()
// _ftol (64-bit truncation, low dword kept).
std::int32_t Truncated(double value) {
    return static_cast<std::int32_t>(static_cast<std::int64_t>(value));
}
#endif

// _ftol(pow(base, exponent) * scale + 0.5) with the game's pow and _ftol,
// in the original's x87 order (fld base; fld g; call pow; fmul; fadd; call
// _ftol). Naked functions: the compiler doesn't know that a `call` inside an
// __asm block changes the xmm registers (our HostPow does), and in a Release
// build an inlined block left the callers' constants in them.
#if S3RE_64BIT()
std::int32_t PowScaledRounded(double base, double exponent, double scale) {
    return Truncated(msvc6::HostPowDoubles(base, exponent) * scale + 0.5);
}
#else
constexpr double kHalf = 0.5;
__declspec(naked) std::int32_t __cdecl PowScaledRounded(double /*base*/, double /*exponent*/, double /*scale*/) {
    __asm {
        fld qword ptr [esp + 4]    // base
        fld qword ptr [esp + 12]   // exponent
        call dword ptr [kPow]
        fmul qword ptr [esp + 20]  // scale
        fadd qword ptr [kHalf]
        call dword ptr [kFtol]
        ret
    }
}
#endif

// _ftol(pow(base, exponent) * scale), the same without the rounding half.
#if S3RE_64BIT()
std::int32_t PowScaled(double base, double exponent, double scale) {
    return Truncated(msvc6::HostPowDoubles(base, exponent) * scale);
}
#else
__declspec(naked) std::int32_t __cdecl PowScaled(double /*base*/, double /*exponent*/, double /*scale*/) {
    __asm {
        fld qword ptr [esp + 4]    // base
        fld qword ptr [esp + 12]   // exponent
        call dword ptr [kPow]
        fmul qword ptr [esp + 20]  // scale
        call dword ptr [kFtol]
        ret
    }
}
#endif

void* Malloc(PngStruct* png, std::uint32_t size) {
    return S3RE_CALL(calls::kPngMalloc, png_malloc)(png, size);
}

// One 256-byte table: entry i = pow(i / 255, g) * 255 rounded.
std::uint8_t* BuildEightBitTable(PngStruct* png, double g) {
    auto* table = static_cast<std::uint8_t*>(Malloc(png, kEightBitEntries));
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(kEightBitEntries); ++i) {
        table[i] = static_cast<std::uint8_t>(PowScaledRounded(i * kInv255, g, 255.0));
    }
    return table;
}

// num tables of 256 words: [i][j] = pow((ig + j * 256) / 65535, g) * 65535
// rounded, ig = (i * png_gamma_shift[shift]) >> 4. Each row pointer is
// stored before the row is filled, as in the original.
std::uint16_t** BuildSixteenBitTables(PngStruct* png, double g, std::int32_t shift, std::int32_t num,
                                      std::uint16_t** PngStruct::*field) {
    png->*field = static_cast<std::uint16_t**>(Malloc(png, static_cast<std::uint32_t>(num) * sizeof(std::uint16_t*)));
    for (std::int32_t i = 0; i < num; ++i) {
        (png->*field)[i] = static_cast<std::uint16_t*>(Malloc(png, kSixteenBitRowBytes));
        const std::uint32_t ig = (g_pngGammaShift[shift] * static_cast<std::uint32_t>(i)) >> 4;
        for (std::uint32_t j = 0; j < 256; ++j) {
            const std::uint32_t value = ig + (j << 8);
            (png->*field)[i][j] =
                static_cast<std::uint16_t>(PowScaledRounded(static_cast<double>(value) * kInv65535, g, 65535.0));
        }
    }
    return png->*field;
}

// The significant bits of the samples: the largest of sBIT red, green and
// blue for colour types, sBIT grey otherwise.
std::int32_t SignificantBits(const PngStruct* png) {
    if ((png->color_type & kPngColorMaskColor) == 0) {
        return png->sig_bit.gray;
    }
    std::int32_t bits = png->sig_bit.red;
    if (png->sig_bit.green > bits) {
        bits = png->sig_bit.green;
    }
    if (png->sig_bit.blue > bits) {
        bits = png->sig_bit.blue;
    }
    return bits;
}

// png_composite: fg * alpha + bg * (255 - alpha) in 16 bits, scaled back
// to 8 bits with rounding.
std::uint8_t Composite(std::uint8_t fg, std::uint8_t alpha, std::uint8_t bg) {
    const auto temp = static_cast<std::uint16_t>(fg * alpha + bg * (255 - alpha) + 128);
    return static_cast<std::uint8_t>((temp + (temp >> 8)) >> 8);
}

// PNG_BACKGROUND_EXPAND: the background colour in the image's terms.
void ExpandBackground(PngStruct* png, std::uint8_t colorType) {
    PngColor16& background = png->background;
    if ((colorType & kPngColorMaskColor) == 0) {
        std::uint16_t gray;
        switch (png->bit_depth) {
            case 1: gray = static_cast<std::uint16_t>(background.gray * 255); break;
            case 2: gray = static_cast<std::uint16_t>(background.gray * 85); break;
            case 4: gray = static_cast<std::uint16_t>(background.gray * 17); break;
            case 8:
            case 16:
                background.red = background.green = background.blue = background.gray;
                return;
            default: return;
        }
        background.gray = gray;
        background.red = background.green = background.blue = gray;
    } else if (colorType == kPngColorTypePalette) {
        const PngColor& entry = png->palette[background.index];
        background.red = entry.red;
        background.green = entry.green;
        background.blue = entry.blue;
        // Invert the tRNS alpha now unless the pixels are expanded later.
        if ((png->transformations & kPngInvertAlpha) != 0 && (png->transformations & kPngExpand) == 0) {
            const std::int32_t count = png->num_trans;
            for (std::int32_t i = 0; i < count; ++i) {
                png->trans[i] = static_cast<std::uint8_t>(255 - png->trans[i]);
            }
        }
    }
}

// g (background to linear light) and gs (background to the screen) by the
// background gamma type; 1.0 for an unknown type.
void BackgroundGammas(const PngStruct* png, double& g, double& gs) {
    switch (png->background_gamma_type) {
        case kBackgroundGammaScreen:
            g = png->screen_gamma;
            gs = 1.0;
            break;
        case kBackgroundGammaFile:
            g = 1.0 / png->gamma;
            gs = 1.0 / (static_cast<double>(png->screen_gamma) * png->gamma);
            break;
        case kBackgroundGammaUnique:
            g = 1.0 / png->background_gamma;
            gs = 1.0 / (static_cast<double>(png->screen_gamma) * png->background_gamma);
            break;
        default:
            g = 1.0;
            gs = 1.0;
            break;
    }
}

// Gamma and background for a palette image: the background in screen and
// linear terms, then every palette entry composited or gamma-corrected.
void GammaBackgroundPalette(PngStruct* png) {
    PngColor back;
    PngColor back1;
    const PngColor16& background = png->background;
    if (png->background_gamma_type == kBackgroundGammaFile) {
        back = {png->gamma_table[background.red], png->gamma_table[background.green],
                png->gamma_table[background.blue]};
        back1 = {png->gamma_to_1[background.red], png->gamma_to_1[background.green],
                 png->gamma_to_1[background.blue]};
    } else {
        double g;
        double gs;
        BackgroundGammas(png, g, gs);
        // (x87 fcomp: an unordered result counts as below the threshold)
        if (!(std::fabs(gs - 1.0) >= kGammaThreshold)) {
            back = {static_cast<std::uint8_t>(background.red), static_cast<std::uint8_t>(background.green),
                    static_cast<std::uint8_t>(background.blue)};
        } else {
            back.red = static_cast<std::uint8_t>(PowScaledRounded(background.red * kInv255, gs, 255.0));
            back.green = static_cast<std::uint8_t>(PowScaledRounded(background.green * kInv255, gs, 255.0));
            back.blue = static_cast<std::uint8_t>(PowScaledRounded(background.blue * kInv255, gs, 255.0));
        }
        back1.red = static_cast<std::uint8_t>(PowScaledRounded(background.red * kInv255, g, 255.0));
        back1.green = static_cast<std::uint8_t>(PowScaledRounded(background.green * kInv255, g, 255.0));
        back1.blue = static_cast<std::uint8_t>(PowScaledRounded(background.blue * kInv255, g, 255.0));
    }

    PngColor* const palette = png->palette;
    const std::int32_t count = png->num_palette;
    for (std::int32_t i = 0; i < count; ++i) {
        PngColor& entry = palette[i];
        if (i < png->num_trans && png->trans[i] != kOpaque) {
            const std::uint8_t alpha = png->trans[i];
            if (alpha == 0) {
                entry = back;
            } else {
                // The alpha is read again for green and blue (0x5a668b,
                // 0x5a66e0), as in the no-gamma loop.
                entry.red = png->gamma_from_1[Composite(png->gamma_to_1[entry.red], alpha, back1.red)];
                entry.green = png->gamma_from_1[Composite(png->gamma_to_1[entry.green], png->trans[i], back1.green)];
                entry.blue = png->gamma_from_1[Composite(png->gamma_to_1[entry.blue], png->trans[i], back1.blue)];
            }
        } else {
            entry.red = png->gamma_table[entry.red];
            entry.green = png->gamma_table[entry.green];
            entry.blue = png->gamma_table[entry.blue];
        }
    }
}

// Gamma and background for grey and RGB images: background_1 (linear) and
// background (screen) from pow(v / m, g or gs) * m + 0.5.
void GammaBackgroundColor(PngStruct* png, std::uint8_t colorType) {
    const double m = static_cast<double>((1u << (png->bit_depth & 31)) - 1);
    double g;
    double gs;
    BackgroundGammas(png, g, gs);
    PngColor16& background = png->background;
    PngColor16& background1 = png->background_1;
    if ((colorType & kPngColorMaskColor) != 0) {
        const double red = background.red / m;
        const double green = background.green / m;
        const double blue = background.blue / m;
        background1.red = static_cast<std::uint16_t>(PowScaledRounded(red, g, m));
        background1.green = static_cast<std::uint16_t>(PowScaledRounded(green, g, m));
        background1.blue = static_cast<std::uint16_t>(PowScaledRounded(blue, g, m));
        background.red = static_cast<std::uint16_t>(PowScaledRounded(red, gs, m));
        background.green = static_cast<std::uint16_t>(PowScaledRounded(green, gs, m));
        background.blue = static_cast<std::uint16_t>(PowScaledRounded(blue, gs, m));
    } else {
        const double gray = background.gray / m;
        background1.gray = static_cast<std::uint16_t>(PowScaledRounded(gray, g, m));
        background.gray = static_cast<std::uint16_t>(PowScaledRounded(gray, gs, m));
    }
}

// PNG_BACKGROUND without PNG_GAMMA on a palette image: entries with tRNS
// composited over the background.
void BackgroundPalette(PngStruct* png) {
    const PngColor back = {static_cast<std::uint8_t>(png->background.red),
                           static_cast<std::uint8_t>(png->background.green),
                           static_cast<std::uint8_t>(png->background.blue)};
    PngColor* const palette = png->palette;
    const std::int32_t count = png->num_trans;
    for (std::int32_t i = 0; i < count; ++i) {
        PngColor& entry = palette[i];
        const std::uint8_t alpha = png->trans[i];
        if (alpha == 0) {
            entry = back;
        } else if (alpha != kOpaque) {
            entry.red = Composite(entry.red, alpha, back.red);
            entry.green = Composite(entry.green, png->trans[i], back.green);
            entry.blue = Composite(entry.blue, png->trans[i], back.blue);
        }
    }
}

// PNG_SHIFT on a palette image: each palette channel shifted right by
// 8 - its significant bits.
void ShiftPalette(PngStruct* png) {
    const auto shiftFor = [](std::uint8_t sigBits) {
        const std::int32_t shift = 8 - sigBits;
        return shift < 0 || shift > 8 ? 0 : shift;
    };
    const std::int32_t shiftRed = shiftFor(png->sig_bit.red);
    const std::int32_t shiftGreen = shiftFor(png->sig_bit.green);
    const std::int32_t shiftBlue = shiftFor(png->sig_bit.blue);
    PngColor* const palette = png->palette;
    for (std::uint16_t i = 0; i < png->num_palette; ++i) {
        palette[i].red = static_cast<std::uint8_t>(palette[i].red >> shiftRed);
        palette[i].green = static_cast<std::uint8_t>(palette[i].green >> shiftGreen);
        palette[i].blue = static_cast<std::uint8_t>(palette[i].blue >> shiftBlue);
    }
}

}  // namespace

// Purpose: Prepares the requested read transformations before the first
// row: expands the background colour, builds the gamma tables and applies
// gamma, background and shift to the palette. The game asks for none of
// gamma, background or shift, so in play only the background copy runs.
void __cdecl png_init_read_transformations(PngStruct* png) {
    const std::uint8_t colorType = png->color_type;
    if ((png->transformations & kPngBackgroundExpand) != 0) {
        ExpandBackground(png, colorType);
    }
    png->background_1 = png->background;

    if ((png->transformations & kPngGamma) != 0) {
        S3RE_CALL(kBuildGammaTable, png_build_gamma_table)(png);
        if ((png->transformations & kPngBackground) != 0) {
            if (colorType == kPngColorTypePalette) {
                GammaBackgroundPalette(png);
            } else {
                GammaBackgroundColor(png, colorType);
            }
        } else if (colorType == kPngColorTypePalette) {
            PngColor* const palette = png->palette;
            for (std::int32_t i = 0; i < png->num_palette; ++i) {
                palette[i].red = png->gamma_table[palette[i].red];
                palette[i].green = png->gamma_table[palette[i].green];
                palette[i].blue = png->gamma_table[palette[i].blue];
            }
        }
    } else if ((png->transformations & kPngBackground) != 0 && colorType == kPngColorTypePalette) {
        BackgroundPalette(png);
    }

    if ((png->transformations & kPngShift) != 0 && colorType == kPngColorTypePalette) {
        ShiftPalette(png);
    }
}

// Purpose: Builds the gamma correction lookup tables (and, for a background
// colour, the tables to and from linear light) before the rows are decoded.
// The game never asks for gamma correction, so it is not reached in play.
void __cdecl png_build_gamma_table(PngStruct* png) {
    if (png->bit_depth <= 8) {
        const double g = 1.0 / (static_cast<double>(png->gamma) * png->screen_gamma);
        png->gamma_table = BuildEightBitTable(png, g);
        if ((png->transformations & kPngBackground) != 0) {
            png->gamma_to_1 = BuildEightBitTable(png, 1.0 / png->gamma);
            png->gamma_from_1 = BuildEightBitTable(png, 1.0 / png->screen_gamma);
        }
        return;
    }

    // The shift: how many low bits of a 16-bit sample the tables ignore.
    const std::int32_t sigBit = SignificantBits(png);
    std::int32_t shift = sigBit > 0 ? 16 - sigBit : 0;
    if ((png->transformations & kPng16To8) != 0 && shift < kMinShift16To8) {
        shift = kMinShift16To8;
    } else if (shift > kMaxShift) {
        shift = kMaxShift;
    } else if (shift < 0) {
        shift = 0;
    }
    png->gamma_shift = static_cast<std::uint8_t>(shift);
    const std::int32_t num = 1 << (kMaxShift - shift);
    const std::uint32_t entries = static_cast<std::uint32_t>(num) << 8;  // num * 256 inputs in all
    double g = 1.0 / (static_cast<double>(png->gamma) * png->screen_gamma);
    png->gamma_16_table = static_cast<std::uint16_t**>(Malloc(png, static_cast<std::uint32_t>(num) * sizeof(std::uint16_t*)));

    if ((png->transformations & kPng16To8) != 0 && (png->transformations & kPngBackground) == 0) {
        // 16 to 8 bits: walk the output values; every input up to the last
        // one that maps to i gets i in both bytes.
        for (std::int32_t i = 0; i < num; ++i) {
            png->gamma_16_table[i] = static_cast<std::uint16_t*>(Malloc(png, kSixteenBitRowBytes));
        }
        g = 1.0 / g;
        const std::uint32_t lowMask = 0xff >> shift;
        const std::int32_t highShift = kMaxShift - shift;
        std::uint32_t last = 0;
        for (std::int32_t i = 0; i < 256; ++i) {
            const double fout = (i + 0.5) * kInv256;
            const auto max = static_cast<std::uint32_t>(PowScaled(fout, g, static_cast<double>(entries)));
            const auto value = static_cast<std::uint16_t>(i | (i << 8));
            while (last <= max) {
                png->gamma_16_table[last & lowMask][last >> highShift] = value;
                ++last;
            }
        }
        while (last < entries) {
            png->gamma_16_table[last & lowMask][last >> highShift] = 0xffff;
            ++last;
        }
    } else {
        for (std::int32_t i = 0; i < num; ++i) {
            png->gamma_16_table[i] = static_cast<std::uint16_t*>(Malloc(png, kSixteenBitRowBytes));
            const std::uint32_t ig = (g_pngGammaShift[shift] * static_cast<std::uint32_t>(i)) >> 4;
            for (std::uint32_t j = 0; j < 256; ++j) {
                const std::uint32_t value = ig + (j << 8);
                png->gamma_16_table[i][j] = static_cast<std::uint16_t>(
                    PowScaledRounded(static_cast<double>(value) * kInv65535, g, 65535.0));
            }
        }
    }

    if ((png->transformations & kPngBackground) != 0) {
        BuildSixteenBitTables(png, 1.0 / png->gamma, shift, num, &PngStruct::gamma_16_to_1);
        BuildSixteenBitTables(png, 1.0 / png->screen_gamma, shift, num, &PngStruct::gamma_16_from_1);
    }
}

#if S3RE_WITH_TESTS
// --- tests ------------------------------------------------------------------------
//
// Both functions run on a png_struct in a test world, the original's and
// ours from the same random start. png_build_gamma_table: png_malloc is a
// bump allocator in the world (sizes logged), so the tables lie at the same
// addresses in both runs and the whole world is compared. Gammas: common
// file / screen values, pairs whose product is exactly 1 or 2 (pow(i / 255,
// 1) * 255 + 0.5 sits right at the rounding edge of every entry), values a
// few ulps off those, random ones, and on the 8-bit path also 0, negative,
// infinite and NaN. The 16-to-8 walk only gets positive finite gammas (a
// negative or NaN one makes the walk run past the tables in both).
// png_init_read_transformations: png_build_gamma_table is a stub that points
// the three 8-bit tables at random tables in the world (64K entries, as the
// background's 16-bit words index them); the palette's tRNS bytes sometimes
// overlap the palette (the original reads them again per channel);
// background gammas near the 0.05 threshold.

namespace {

std::uint32_t FloatBits(float value) {
    std::uint32_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

float BitsFloat(std::uint32_t bits) {
    float value;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

float PickGamma(test::Rng& rng, bool odd) {
    static const float kValues[] = {0.45455f, 0.45f, 1.0f / 2.2f, 2.2f, 1.0f, 0.5f, 2.0f, 0.25f, 4.0f, 1.7f, 0.8f,
                                    1.25f, 0.1f, 3.0f};
    const std::uint32_t r = rng.Below(10);
    const float base = kValues[rng.Below(sizeof(kValues) / sizeof(kValues[0]))];
    if (r < 5) {
        return base;
    }
    if (r < 7) {
        return BitsFloat(FloatBits(base) + static_cast<std::uint32_t>(rng.Range(-3, 3)));
    }
    if (r < 9 || !odd) {
        return 0.05f + static_cast<float>(rng.Below(1u << 20)) * (5.0f / (1u << 20));
    }
    static const float kOdd[] = {0.0f, -1.0f, -0.45f, std::numeric_limits<float>::infinity(),
                                 std::numeric_limits<float>::quiet_NaN(), 1e-30f, 1e30f, 1e-40f};
    return kOdd[rng.Below(sizeof(kOdd) / sizeof(kOdd[0]))];
}

// The file and screen gamma: half the time a pair with an exact product.
void PickGammaPair(test::Rng& rng, PngStruct& png, bool odd) {
    static const float kPairs[][2] = {{0.5f, 2.0f}, {2.0f, 0.5f}, {1.0f, 1.0f}, {0.25f, 4.0f}, {0.5f, 1.0f},
                                      {1.0f, 2.0f}, {0.25f, 2.0f}, {4.0f, 0.5f}, {0.5f, 0.5f}, {2.0f, 2.0f}};
    if (rng.Chance(1, 2)) {
        const auto& pair = kPairs[rng.Below(sizeof(kPairs) / sizeof(kPairs[0]))];
        png.gamma = pair[0];
        png.screen_gamma = pair[1];
        return;
    }
    png.gamma = PickGamma(rng, odd);
    png.screen_gamma = PickGamma(rng, odd);
}

// --- png_build_gamma_table --------------------------------------------------------

constexpr std::size_t kHeapBytes = 458752;  // three sets of 256 16-bit rows and their pointers

struct GammaTableWorld {
    PngStruct png;
    std::uint8_t heap[kHeapBytes];
};

GammaTableWorld* g_tableWorld = nullptr;
std::size_t g_heapNext = 0;
std::vector<std::uint32_t>* g_mallocLog = nullptr;

void* __cdecl BumpMalloc(PngStruct* png, std::uint32_t size) {
    g_mallocLog->push_back(size);
    g_mallocLog->push_back(png == &g_tableWorld->png ? 1 : 0);
    if (size > kHeapBytes - g_heapNext) {
        return nullptr;  // (never: the heap holds the largest set)
    }
    void* block = g_tableWorld->heap + g_heapNext;
    g_heapNext = (g_heapNext + size + 7) & ~static_cast<std::size_t>(7);
    return block;
}

bool CompareBuildGammaTable(test::Context& ctx, PngBuildGammaTableFn candidate, int cases) {
    auto world = std::make_unique<GammaTableWorld>();
    auto initial = std::make_unique<GammaTableWorld>();
    auto first = std::make_unique<GammaTableWorld>();
    const test::ScopedJump malloc(calls::kPngMalloc, reinterpret_cast<const void*>(&BumpMalloc));
    static const std::uint8_t kTypes[] = {0, 2, 3, 4, 6};
    static const std::uint8_t kDepths[] = {1, 2, 4, 8, 16, 16};
    bool same = true;
    for (int i = 0; i < cases && same; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(world.get(), sizeof(GammaTableWorld));
        PngStruct& png = world->png;
        png.bit_depth = rng.Chance(1, 10) ? static_cast<std::uint8_t>(rng.Next32()) : kDepths[rng.Below(6)];
        png.color_type = rng.Chance(1, 10) ? static_cast<std::uint8_t>(rng.Next32()) : kTypes[rng.Below(5)];
        png.transformations = rng.Next32() & ~(kPngBackground | kPng16To8);
        if (rng.Chance(1, 2)) {
            png.transformations |= kPngBackground;
        }
        if (rng.Chance(1, 2)) {
            png.transformations |= kPng16To8;
        }
        // The significant bits: mostly a shift of 4..8 (few tables), now and
        // then 0..3 (up to 256 rows) or anything.
        std::uint8_t sig = static_cast<std::uint8_t>(16 - rng.Range(4, 8));
        if (rng.Chance(1, 12)) {
            sig = static_cast<std::uint8_t>(16 - rng.Range(0, 3));
        } else if (rng.Chance(1, 8)) {
            sig = static_cast<std::uint8_t>(rng.Chance(1, 2) ? rng.Below(18) : rng.Next32());
        }
        png.sig_bit.gray = sig;
        png.sig_bit.red = rng.Chance(1, 2) ? sig : static_cast<std::uint8_t>(rng.Below(sig + 1u));
        png.sig_bit.green = rng.Chance(1, 2) ? sig : static_cast<std::uint8_t>(rng.Below(sig + 1u));
        png.sig_bit.blue = rng.Chance(1, 2) ? sig : static_cast<std::uint8_t>(rng.Below(sig + 1u));
        const bool walk = png.bit_depth > 8 && (png.transformations & kPng16To8) != 0 &&
                          (png.transformations & kPngBackground) == 0;
        PickGammaPair(rng, png, !walk);
        if (walk && !(png.gamma * png.screen_gamma > 0.0f)) {
            png.gamma = 1.0f;
        }
        *initial = *world;
        std::vector<std::uint32_t> logs[2];
        for (int run = 0; run < 2; ++run) {
            if (run == 1) {
                *first = *world;
                *world = *initial;
            }
            g_tableWorld = world.get();
            g_heapNext = 0;
            g_mallocLog = &logs[run];
            (run == 0 ? Original_png_build_gamma_table : candidate)(&world->png);
        }
        same = S3RE_EXPECT(logs[0] == logs[1]);
        same &= S3RE_EXPECT_MEM_EQ(first.get(), world.get(), sizeof(GammaTableWorld));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: depth %u, type %u, transformations %x, sBIT %u, gamma %08x, "
                     "screen %08x", i, initial->png.bit_depth, initial->png.color_type,
                     initial->png.transformations, sig, FloatBits(initial->png.gamma),
                     FloatBits(initial->png.screen_gamma));
        }
    }
    g_tableWorld = nullptr;
    g_mallocLog = nullptr;
    return same;
}

// Wrong: the 8-bit table rounds entry 128 the other way.
void __cdecl WrongBuildGammaTable(PngStruct* png) {
    png_build_gamma_table(png);
    if (png->bit_depth <= 8) {
        png->gamma_table[128] ^= 1;
    }
}

// --- png_init_read_transformations ------------------------------------------------

constexpr std::size_t kWideTable = 0x10000;  // indexed by 16-bit background words

struct InitWorld {
    PngStruct png;
    PngColor palette[320];
    std::uint8_t trans[320];
    std::uint8_t gammaTable[kWideTable];
    std::uint8_t gammaFrom1[kWideTable];
    std::uint8_t gammaTo1[kWideTable];
};

InitWorld* g_initWorld = nullptr;
std::vector<std::uint32_t>* g_buildLog = nullptr;

void __cdecl StubBuildGammaTable(PngStruct* png) {
    g_buildLog->push_back(png == &g_initWorld->png ? 1 : 0);
    png->gamma_table = g_initWorld->gammaTable;
    png->gamma_from_1 = g_initWorld->gammaFrom1;
    png->gamma_to_1 = g_initWorld->gammaTo1;
}

// A background gamma g with 1 / (screen * g) near 1 +- 0.05 (screen 1).
float NearThreshold(test::Rng& rng) {
    static const float kEdges[] = {1.0f / 1.05f, 1.0f / 0.95f, 1.0f / 1.0499999f, 1.0f / 0.9500001f};
    return BitsFloat(FloatBits(kEdges[rng.Below(4)]) + static_cast<std::uint32_t>(rng.Range(-2, 2)));
}

bool CompareInitReadTransformations(test::Context& ctx, PngBuildGammaTableFn candidate, int cases) {
    auto world = std::make_unique<InitWorld>();
    auto initial = std::make_unique<InitWorld>();
    auto first = std::make_unique<InitWorld>();
    const test::ScopedJump build(kBuildGammaTable, reinterpret_cast<const void*>(&StubBuildGammaTable));
    static const std::uint8_t kTypes[] = {0, 2, 3, 3, 4, 6};
    static const std::uint8_t kDepths[] = {1, 2, 4, 8, 16};
    static const std::uint32_t kBits[] = {kPngShift, kPngBackground, kPngBackgroundExpand, kPngExpand, kPngGamma,
                                          kPngInvertAlpha};
    bool same = true;
    for (int i = 0; i < cases && same; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(world.get(), sizeof(InitWorld));
        PngStruct& png = world->png;
        png.transformations = rng.Next32();
        for (std::uint32_t bit : kBits) {
            png.transformations = rng.Chance(1, 2) ? png.transformations | bit : png.transformations & ~bit;
        }
        png.color_type = rng.Chance(1, 12) ? static_cast<std::uint8_t>(rng.Next32()) : kTypes[rng.Below(6)];
        png.bit_depth = rng.Chance(1, 10) ? static_cast<std::uint8_t>(rng.Below(40)) : kDepths[rng.Below(5)];
        png.palette = world->palette;
        png.trans = rng.Chance(1, 6) ? reinterpret_cast<std::uint8_t*>(world->palette) + rng.Below(6) : world->trans;
        png.num_palette = static_cast<std::uint16_t>(rng.Chance(1, 4) ? rng.Below(4) : rng.Below(301));
        png.num_trans = static_cast<std::uint16_t>(rng.Chance(1, 4) ? rng.Below(4) : rng.Below(301));
        // tRNS: plenty of opaque and fully transparent entries.
        for (std::uint8_t& t : world->trans) {
            const std::uint32_t r = rng.Below(4);
            t = r == 0 ? 0 : r == 1 ? kOpaque : t;
        }
        png.background_gamma_type =
            rng.Chance(1, 10) ? static_cast<std::uint8_t>(rng.Next32()) : static_cast<std::uint8_t>(rng.Below(4));
        PickGammaPair(rng, png, true);
        png.background_gamma = PickGamma(rng, true);
        if (rng.Chance(1, 4)) {
            png.screen_gamma = 1.0f;
            if (png.background_gamma_type == kBackgroundGammaFile) {
                png.gamma = NearThreshold(rng);
            } else {
                png.background_gamma = NearThreshold(rng);
            }
        }
        if (rng.Chance(1, 2)) {
            // A background within the image's range.
            const std::uint32_t limit = png.bit_depth < 16 ? (1u << (png.bit_depth & 15)) : 0x10000;
            png.background.red = static_cast<std::uint16_t>(rng.Below(limit));
            png.background.green = static_cast<std::uint16_t>(rng.Below(limit));
            png.background.blue = static_cast<std::uint16_t>(rng.Below(limit));
            png.background.gray = static_cast<std::uint16_t>(rng.Below(limit));
        }
        *initial = *world;
        std::vector<std::uint32_t> logs[2];
        for (int run = 0; run < 2; ++run) {
            if (run == 1) {
                *first = *world;
                *world = *initial;
            }
            g_initWorld = world.get();
            g_buildLog = &logs[run];
            (run == 0 ? Original_png_init_read_transformations : candidate)(&world->png);
        }
        same = S3RE_EXPECT(logs[0] == logs[1]);
        same &= S3RE_EXPECT_MEM_EQ(first.get(), world.get(), sizeof(InitWorld));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__,
                     "  case %d: type %u, depth %u, transformations %x, background gamma type %u, gamma %08x, "
                     "screen %08x, background gamma %08x",
                     i, initial->png.color_type, initial->png.bit_depth, initial->png.transformations,
                     initial->png.background_gamma_type, FloatBits(initial->png.gamma),
                     FloatBits(initial->png.screen_gamma), FloatBits(initial->png.background_gamma));
        }
    }
    g_initWorld = nullptr;
    g_buildLog = nullptr;
    return same;
}

// Wrong: palette entry 0's green changed after gamma correction with a
// background.
void __cdecl WrongInitReadTransformations(PngStruct* png) {
    const std::uint32_t transformations = png->transformations;
    png_init_read_transformations(png);
    if ((transformations & (kPngGamma | kPngBackground)) == (kPngGamma | kPngBackground) &&
        png->color_type == kPngColorTypePalette && png->num_palette > 0) {
        png->palette[0].green ^= 0x40;
    }
}

}  // namespace

S3RE_TEST(PngGamma_MatchOriginal) {
    CompareBuildGammaTable(ctx, &png_build_gamma_table, 1500);
    CompareInitReadTransformations(ctx, &png_init_read_transformations, 20000);
}

S3RE_TEST(PngGamma_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareBuildGammaTable(probe, &WrongBuildGammaTable, 1500);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    CompareInitReadTransformations(probe2, &WrongInitReadTransformations, 20000);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::thirdparty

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
// is unreachable in the game.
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

// _ftol (64-bit truncation, low dword kept).
std::int32_t Truncated(double value) {
    return static_cast<std::int32_t>(static_cast<std::int64_t>(value));
}

// _ftol(pow(base, exponent) * scale + 0.5) with the game's pow and _ftol,
// in the original's x87 order (fld base; fld g; call pow; fmul; fadd; call
// _ftol). Naked functions: the compiler doesn't know that a `call` inside an
// __asm block changes the xmm registers (our HostPow does), and in a Release
// build an inlined block left the callers' constants in them.
std::int32_t PowScaledRounded(double base, double exponent, double scale) {
    return Truncated(msvc6::HostPowDoubles(base, exponent) * scale + 0.5);
}

// _ftol(pow(base, exponent) * scale), the same without the rounding half.
std::int32_t PowScaled(double base, double exponent, double scale) {
    return Truncated(msvc6::HostPowDoubles(base, exponent) * scale);
}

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

}  // namespace s3re::thirdparty

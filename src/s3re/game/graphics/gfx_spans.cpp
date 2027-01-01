// The innermost loops of sprites and shadows: each draws one horizontal run of pixels, and the brightness picks the
// function. Level i of 32 scales each colour channel by (i + 1) / 32 as the original does, by adding shifted copies
// (bit 4 of i + 1 adds x >> 1, bit 0 x >> 5), which rounds each of them; level 31 copies, and level 0 is black.

#include "game/graphics/gfx_spans.h"
#include "game/graphics/gfx_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/raw.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/address_number.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::int32_t kInvalidShadowMethodLine = 2847;

constexpr std::uint32_t kShadowMethodHalve = 0;
constexpr std::uint32_t kShadowMethodDither = 1;

// The dither mask index runs over 16 entries, the shadow phase over 32.
constexpr std::uint32_t kMaskIndexWrap = 15;
constexpr std::uint32_t kShadowPhaseWrap = 31;

// Two neighbouring pixels at once; the image data is a byte stream.
std::uint32_t LoadPair(const void* pixels) {
    std::uint32_t pair;
    std::memcpy(&pair, pixels, sizeof(pair));
    return pair;
}
std::uint16_t LoadPixel(const std::uint8_t* rle) {
    std::uint16_t pixel;
    std::memcpy(&pixel, rle, sizeof(pixel));
    return pixel;
}
void StorePair(std::uint16_t* pixels, std::uint32_t pair) { std::memcpy(pixels, &pair, sizeof(pair)); }

// x scaled by fraction/32 (fraction 2..31) as the original's sum of
// shifted, masked copies; masks = g_shadeMasks pair (dwords) or pixel.
std::uint32_t ScaleBy32nds(std::uint32_t x, std::uint32_t fraction, const std::uint32_t (&masks)[5]) {
    std::uint32_t sum = 0;
    for (std::uint32_t shift = 1; shift <= 5; ++shift) {
        if (fraction & (16u >> (shift - 1))) {
            sum += (x >> shift) & masks[shift - 1];
        }
    }
    return sum;
}

// x scaled by fraction/8 (fraction 2..7) with the single-pixel masks.
std::uint32_t ScaleBy8ths(std::uint32_t x, std::uint32_t fraction) {
    std::uint32_t sum = 0;
    for (std::uint32_t shift = 1; shift <= 3; ++shift) {
        if (fraction & (4u >> (shift - 1))) {
            sum += (x >> shift) & g_shadeMasks->pixel[shift - 1];
        }
    }
    return sum;
}

constexpr int kShadeBlack = 0;
constexpr int kShadeCopy = 31;

template <int kLevel>
void ShadeSpan(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell, std::uint32_t odd) {
    static_assert(kLevel >= 0 && kLevel < 32);
    constexpr std::uint32_t kFraction = kLevel + 1;
    std::uint16_t* dst = *dstCell;
    const std::uint8_t* src = *srcCell;
    for (; dst != dstEnd; dst += 2, src += 4) {
        if constexpr (kLevel == kShadeBlack) {
            StorePair(dst, 0);
        } else if constexpr (kLevel == kShadeCopy) {
            StorePair(dst, LoadPair(src));
        } else {
            StorePair(dst, ScaleBy32nds(LoadPair(src), kFraction, g_shadeMasks->pair));
        }
    }
    if (static_cast<std::uint8_t>(odd) != 0) {
        if constexpr (kLevel == kShadeBlack) {
            *dst = 0;
        } else if constexpr (kLevel == kShadeCopy) {
            *dst = LoadPixel(src);
        } else {
            *dst = static_cast<std::uint16_t>(ScaleBy32nds(LoadPixel(src), kFraction, g_shadeMasks->pixel));
        }
        ++dst;
        src += 2;
    }
    *dstCell = dst;
    *srcCell = src;
}

constexpr int kMaskedBlack = 0;
constexpr int kMaskedCopy = 7;

template <int kLevel>
void MaskedSpan(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell, const std::uint8_t* mask,
                std::uint32_t* maskIndex) {
    static_assert(kLevel >= 0 && kLevel < 8);
    std::uint16_t* dst = *dstCell;
    const std::uint8_t* src = *srcCell;
    for (; dst != dstEnd; ++dst, src += 2) {
        if (mask[*maskIndex] != 0) {
            if constexpr (kLevel == kMaskedBlack) {
                *dst = 0;
            } else if constexpr (kLevel == kMaskedCopy) {
                *dst = LoadPixel(src);
            } else {
                *dst = static_cast<std::uint16_t>(ScaleBy8ths(LoadPixel(src), kLevel + 1));
            }
        }
        // Read again: the pixel just written may be the index itself.
        *maskIndex = (*maskIndex + 1) & kMaskIndexWrap;
    }
    *dstCell = dst;
    *srcCell = src;
}

}  // namespace

void ShadeSpan16_Level00(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<0>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f48e0, ShadeSpan16_Level00);
void ShadeSpan16_Level01(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<1>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f4920, ShadeSpan16_Level01);
void ShadeSpan16_Level02(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<2>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f4980, ShadeSpan16_Level02);
void ShadeSpan16_Level03(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<3>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f4a00, ShadeSpan16_Level03);
void ShadeSpan16_Level04(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<4>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f4a60, ShadeSpan16_Level04);
void ShadeSpan16_Level05(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<5>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f4ae0, ShadeSpan16_Level05);
void ShadeSpan16_Level06(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<6>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f4b60, ShadeSpan16_Level06);
void ShadeSpan16_Level07(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<7>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f4c00, ShadeSpan16_Level07);
void ShadeSpan16_Level08(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<8>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f4c60, ShadeSpan16_Level08);
void ShadeSpan16_Level09(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<9>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f4ce0, ShadeSpan16_Level09);
void ShadeSpan16_Level10(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<10>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f4d60, ShadeSpan16_Level10);
void ShadeSpan16_Level11(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<11>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f4e00, ShadeSpan16_Level11);
void ShadeSpan16_Level12(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<12>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f4e80, ShadeSpan16_Level12);
void ShadeSpan16_Level13(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<13>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f4f20, ShadeSpan16_Level13);
void ShadeSpan16_Level14(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<14>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f4fc0, ShadeSpan16_Level14);
void ShadeSpan16_Level15(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<15>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f5070, ShadeSpan16_Level15);
void ShadeSpan16_Level16(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<16>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f50d0, ShadeSpan16_Level16);
void ShadeSpan16_Level17(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<17>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f5140, ShadeSpan16_Level17);
void ShadeSpan16_Level18(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<18>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f51b0, ShadeSpan16_Level18);
void ShadeSpan16_Level19(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<19>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f5250, ShadeSpan16_Level19);
void ShadeSpan16_Level20(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<20>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f52c0, ShadeSpan16_Level20);
void ShadeSpan16_Level21(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<21>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f5360, ShadeSpan16_Level21);
void ShadeSpan16_Level22(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<22>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f5400, ShadeSpan16_Level22);
void ShadeSpan16_Level23(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<23>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f54b0, ShadeSpan16_Level23);
void ShadeSpan16_Level24(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<24>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f5520, ShadeSpan16_Level24);
void ShadeSpan16_Level25(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<25>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f55c0, ShadeSpan16_Level25);
void ShadeSpan16_Level26(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<26>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f5660, ShadeSpan16_Level26);
void ShadeSpan16_Level27(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<27>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f5710, ShadeSpan16_Level27);
void ShadeSpan16_Level28(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<28>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f57b0, ShadeSpan16_Level28);
void ShadeSpan16_Level29(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<29>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f5860, ShadeSpan16_Level29);
void ShadeSpan16_Level30(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<30>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f5910, ShadeSpan16_Level30);
void ShadeSpan16_Level31(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         std::uint32_t odd) {
    ShadeSpan<31>(dstCell, dstEnd, srcCell, odd);
}
S3RE_FUNCTION(0x005f59e0, ShadeSpan16_Level31);

// All levels: draw one run of a sprite's pixels through a 16-entry dither mask, at one of 8 brightness levels (the
// "dissolving" top rows of a building that is being built).
void MaskedSpan16_Level0(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         const std::uint8_t* mask, std::uint32_t* maskIndex) {
    MaskedSpan<0>(dstCell, dstEnd, srcCell, mask, maskIndex);
}
S3RE_FUNCTION(0x005fb470, MaskedSpan16_Level0);
void MaskedSpan16_Level1(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         const std::uint8_t* mask, std::uint32_t* maskIndex) {
    MaskedSpan<1>(dstCell, dstEnd, srcCell, mask, maskIndex);
}
S3RE_FUNCTION(0x005fb410, MaskedSpan16_Level1);
void MaskedSpan16_Level2(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         const std::uint8_t* mask, std::uint32_t* maskIndex) {
    MaskedSpan<2>(dstCell, dstEnd, srcCell, mask, maskIndex);
}
S3RE_FUNCTION(0x005fb3a0, MaskedSpan16_Level2);
void MaskedSpan16_Level3(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         const std::uint8_t* mask, std::uint32_t* maskIndex) {
    MaskedSpan<3>(dstCell, dstEnd, srcCell, mask, maskIndex);
}
S3RE_FUNCTION(0x005fb340, MaskedSpan16_Level3);
void MaskedSpan16_Level4(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         const std::uint8_t* mask, std::uint32_t* maskIndex) {
    MaskedSpan<4>(dstCell, dstEnd, srcCell, mask, maskIndex);
}
S3RE_FUNCTION(0x005fb2d0, MaskedSpan16_Level4);
void MaskedSpan16_Level5(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         const std::uint8_t* mask, std::uint32_t* maskIndex) {
    MaskedSpan<5>(dstCell, dstEnd, srcCell, mask, maskIndex);
}
S3RE_FUNCTION(0x005fb260, MaskedSpan16_Level5);
void MaskedSpan16_Level6(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         const std::uint8_t* mask, std::uint32_t* maskIndex) {
    MaskedSpan<6>(dstCell, dstEnd, srcCell, mask, maskIndex);
}
S3RE_FUNCTION(0x005fb1d0, MaskedSpan16_Level6);
void MaskedSpan16_Level7(std::uint16_t** dstCell, std::uint16_t* dstEnd, const std::uint8_t** srcCell,
                         const std::uint8_t* mask, std::uint32_t* maskIndex) {
    MaskedSpan<7>(dstCell, dstEnd, srcCell, mask, maskIndex);
}
S3RE_FUNCTION(0x005fb180, MaskedSpan16_Level7);

void ShadowSpan_Dither(std::uint16_t** dstCell, std::uint16_t* dstEnd, std::uint32_t* phaseCell, std::uint32_t parity);
void ShadowSpan_Halve(std::uint16_t** dstCell, std::uint16_t* dstEnd, std::uint32_t* phaseCell, std::uint32_t parity);
void SelectBrightnessSpans(std::uint32_t brightness);
void SetShadowSpan(std::uint32_t halfMask16, std::uint32_t halfMask32, std::uint32_t mask18, std::uint32_t mask1c,
                   std::uint32_t method);

S3RE_FUNCTION(0x005fd080, ShadowSpan_Dither);

// Draws one run of a shadow as a black checkerboard (shadow method 1, probably for slow machines).
void ShadowSpan_Dither(std::uint16_t** dstCell, std::uint16_t* dstEnd, std::uint32_t* phaseCell, std::uint32_t parity) {
    std::uint16_t* dst = *dstCell;
    std::uint32_t phase = *phaseCell;  // read once
    if (dst >= dstEnd) {
        return;
    }
    do {
        if ((phase + parity) & 1) {
            *dst = 0;
        }
        ++dst;
        phase = (phase + 1) & kShadowPhaseWrap;
    } while (dst != dstEnd);
    *dstCell = dst;
    *phaseCell = phase;
}

S3RE_FUNCTION(0x005fd0c0, ShadowSpan_Halve);

// Draws one run of a shadow by halving the brightness of what is already on the screen (shadow method 0, the default).
void ShadowSpan_Halve(std::uint16_t** dstCell, std::uint16_t* dstEnd, std::uint32_t* /*phaseCell*/,
                      std::uint32_t /*parity*/) {
    std::uint16_t* dst = *dstCell;
    if (dst >= dstEnd) {
        return;
    }
    if ((msvc6::AddressNumber(dst) & 2) != 0) {  // one pixel up to a 4-byte boundary
        *dst = static_cast<std::uint16_t>((*dst >> 1) & g_shadeMasks->pixel[0]);
        ++dst;
    }
    std::uint16_t* const alignedEnd = dstEnd - ((msvc6::AddressNumber(dstEnd) & 2) != 0 ? 1 : 0);
    for (; dst != alignedEnd; dst += 2) {
        StorePair(dst, (LoadPair(dst) >> 1) & g_shadeMasks->pair[0]);
    }
    if (alignedEnd != dstEnd) {
        *dst = static_cast<std::uint16_t>((*dst >> 1) & g_shadeMasks->pixel[0]);
        ++dst;
    }
    *dstCell = dst;
}

S3RE_FUNCTION(0x005fb4c0, SelectBrightnessSpans);

// Picks the two span functions for drawing sprites at a brightness (0..255).
void SelectBrightnessSpans(std::uint32_t brightness) {
    const ShadeSpanFn shade = g_shadeSpans[brightness >> 3];
    const MaskedSpanFn masked = g_maskedSpans[brightness >> 5];
    g_shadeSpan = shade;
    g_maskedSpan = masked;
}

S3RE_FUNCTION(0x005fcd30, SetShadowSpan);

// Chooses how shadows are drawn (halved or dithered) and keeps the pixel-format masks for them.
void SetShadowSpan(std::uint32_t halfMask16, std::uint32_t halfMask32, std::uint32_t mask18, std::uint32_t mask1c,
                   std::uint32_t method) {
    g_shadowSpan->halfMask16 = halfMask16;
    g_shadowSpan->mask18 = mask18;
    g_shadowSpan->halfMask32 = halfMask32;
    g_shadowSpan->mask1c = mask1c;
    g_shadowSpan->method = method;
    if (method == kShadowMethodDither) {
        g_shadowSpan->span = &ShadowSpan_Dither;
    } else if (method == kShadowMethodHalve) {
        g_shadowSpan->span = &ShadowSpan_Halve;
    } else {
        Win32_ThrowAssertmentFailed(texts::kInvalidShadowMethod, texts::kGraphicsDataFile, kInvalidShadowMethodLine);
    }
}

S3RE_METHOD(0x005faa70, gfx::CGraphicsData::SetShadowMethod);

// The graphics object's way to choose the shadow drawing method (from the game's settings).
void gfx::CGraphicsData::SetShadowMethod(std::uint32_t method) {
    SetShadowSpan(g_shadeMasks->pixel[0], g_shadeMasks->pair[0], g_shadeMasks->shadow[0], g_shadeMasks->shadow[1],
                  method);
}

}  // namespace s3re::game

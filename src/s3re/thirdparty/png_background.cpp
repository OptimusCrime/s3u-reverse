// libpng 1.0.2's png_do_background (pngrtran.c), statically linked into
// S3.EXE (re/picture_code.md). cdecl, 12 arguments.
//
// png_do_background (0x005a7900): (row_info, row, trans_values, background,
//   background_1, gamma_table, gamma_from_1, gamma_to_1, gamma_16,
//   gamma_16_from_1, gamma_16_to_1, gamma_shift). Nothing without a
//   background, nor for alpha colour types without trans_values. Grey
//   1/2/4/8/16 and RGB 8/16 bits: pixels equal to the tRNS colour become
//   the background, the others go through the gamma table when there is
//   one (2 and 4 bits: the sample spread to 8 bits as the index, the top
//   bits of the result kept). Grey-alpha and RGBA 8/16 bits: opaque pixels
//   through the gamma table (copied without one), transparent ones become
//   the background, the rest are composited: with gamma tables in linear
//   light (gamma_to_1 / gamma_16_to_1, then gamma_from_1 /
//   gamma_16_from_1 indexed [(v & 0xff) >> shift][v >> 8]), otherwise
//   directly. Kept from the original: grey-alpha composites over
//   background_1 in all four paths, RGBA 8 bits with gamma over
//   background_1, RGBA without gamma and RGBA 16 bits with gamma over
//   background. Afterwards an alpha colour type loses its alpha channel
//   (colour type, channels, pixel depth, row bytes).
//
// Only reached under PNG_BACKGROUND (0x80), which the game's DoDecode never
// sets (docs/todo/evidence.md).

#include "hooks.h"
#include "test/difftest.h"
#include "thirdparty/png_struct.h"

#include <cstdint>
#include <cstring>
#include <memory>

namespace s3re::thirdparty {

using PngDoBackgroundFn = void(__cdecl*)(PngRowInfo* info, std::uint8_t* row, const PngColor16* transValues,
                                         const PngColor16* background, const PngColor16* background1,
                                         const std::uint8_t* gammaTable, const std::uint8_t* gammaFrom1,
                                         const std::uint8_t* gammaTo1, std::uint16_t** gamma16,
                                         std::uint16_t** gamma16From1, std::uint16_t** gamma16To1,
                                         std::int32_t gammaShift);

void __cdecl png_do_background(PngRowInfo* info, std::uint8_t* row, const PngColor16* transValues,
                               const PngColor16* background, const PngColor16* background1,
                               const std::uint8_t* gammaTable, const std::uint8_t* gammaFrom1,
                               const std::uint8_t* gammaTo1, std::uint16_t** gamma16, std::uint16_t** gamma16From1,
                               std::uint16_t** gamma16To1, std::int32_t gammaShift);

S3RE_HOOK(0x005a7900, png_do_background, PngDoBackgroundFn, Original_png_do_background, png_do_background);

namespace {

constexpr std::uint8_t kOpaque8 = 0xff;
constexpr std::uint16_t kOpaque16 = 0xffff;

// png_composite: 8-bit fg over bg with alpha, rounded.
std::uint8_t Composite(std::uint32_t fg, std::uint32_t alpha, std::uint32_t bg) {
    const auto temp = static_cast<std::uint16_t>(fg * alpha + bg * (255 - alpha) + 128);
    return static_cast<std::uint8_t>((temp + (temp >> 8)) >> 8);
}

// png_composite_16: the same in 16 bits (32-bit arithmetic).
std::uint16_t Composite16(std::uint32_t fg, std::uint32_t alpha, std::uint32_t bg) {
    const std::uint32_t temp = fg * alpha + bg * (65535 - alpha) + 32768;
    return static_cast<std::uint16_t>((temp + (temp >> 16)) >> 16);
}

std::uint16_t Read16(const std::uint8_t* p) {
    return static_cast<std::uint16_t>((p[0] << 8) + p[1]);
}

void Write16(std::uint8_t* p, std::uint16_t v) {
    p[0] = static_cast<std::uint8_t>(v >> 8);
    p[1] = static_cast<std::uint8_t>(v & 0xff);
}

// A 16-bit table lookup: table[low byte >> shift][high byte] (x86 shift
// count).
std::uint16_t Lookup16(std::uint16_t** table, const std::uint8_t* p, std::int32_t shift) {
    return table[p[1] >> (shift & 31)][p[0]];
}

// Linear-light value v back to the screen: from_1[(v & 0xff) >> shift][v >> 8].
std::uint16_t FromLinear16(std::uint16_t** table, std::uint16_t v, std::int32_t shift) {
    return table[(v & 0xff) >> (shift & 31)][v >> 8];
}

// Grey at 1, 2 or 4 bits: `bits` per sample, packed from the high bits.
// With a gamma table (2 and 4 bits) non-tRNS samples go through it.
void GreyPacked(std::uint8_t* row, std::uint32_t width, std::uint32_t bits, const PngColor16* transValues,
                const PngColor16* background, const std::uint8_t* gammaTable) {
    const std::int32_t top = 8 - static_cast<std::int32_t>(bits);
    const std::uint32_t mask = (1u << bits) - 1;
    // 0x7f7f, 0x3f3f, 0x0f0f: clears the sample at `shift`.
    const std::uint32_t keep = (0xff >> bits) * 0x101;
    std::uint8_t* sp = row;
    std::int32_t shift = top;
    for (std::uint32_t i = 0; i < width; ++i) {
        const auto p = static_cast<std::uint16_t>((*sp >> shift) & mask);
        if (p == transValues->gray) {
            *sp &= static_cast<std::uint8_t>((keep >> (top - shift)) & 0xff);
            *sp |= static_cast<std::uint8_t>(background->gray << shift);
        } else if (gammaTable != nullptr) {
            // The sample spread to 8 bits as the index, the top bits kept.
            std::uint32_t index = 0;
            for (std::uint32_t b = 0; b < 8; b += bits) {
                index |= static_cast<std::uint32_t>(p) << b;
            }
            const auto g = static_cast<std::uint8_t>((gammaTable[index] >> top) & mask);
            *sp &= static_cast<std::uint8_t>((keep >> (top - shift)) & 0xff);
            *sp |= static_cast<std::uint8_t>(g << shift);
        }
        if (shift == 0) {
            shift = top;
            ++sp;
        } else {
            shift -= static_cast<std::int32_t>(bits);
        }
    }
}

}  // namespace

// Purpose: Replaces transparent pixels (tRNS colour or alpha) with the
// background colour, compositing partly transparent ones, and drops the
// alpha channel. The game never asks for a background, so this is not
// reached in play.
void __cdecl png_do_background(PngRowInfo* info, std::uint8_t* row, const PngColor16* transValues,
                               const PngColor16* background, const PngColor16* background1,
                               const std::uint8_t* gammaTable, const std::uint8_t* gammaFrom1,
                               const std::uint8_t* gammaTo1, std::uint16_t** gamma16, std::uint16_t** gamma16From1,
                               std::uint16_t** gamma16To1, std::int32_t gammaShift) {
    const std::uint32_t width = info->width;
    if (background == nullptr) {
        return;
    }
    if ((info->color_type & kPngColorMaskAlpha) != 0 &&
        (info->color_type == kPngColorTypePalette || transValues == nullptr)) {
        return;
    }

    switch (info->color_type) {
        case kPngColorTypeGray:
            switch (info->bit_depth) {
                case 1: GreyPacked(row, width, 1, transValues, background, nullptr); break;
                case 2: GreyPacked(row, width, 2, transValues, background, gammaTable); break;
                case 4: GreyPacked(row, width, 4, transValues, background, gammaTable); break;
                case 8: {
                    std::uint8_t* sp = row;
                    for (std::uint32_t i = 0; i < width; ++i, ++sp) {
                        if (*sp == transValues->gray) {
                            *sp = static_cast<std::uint8_t>(background->gray);
                        } else if (gammaTable != nullptr) {
                            *sp = gammaTable[*sp];
                        }
                    }
                    break;
                }
                case 16: {
                    std::uint8_t* sp = row;
                    for (std::uint32_t i = 0; i < width; ++i, sp += 2) {
                        if (Read16(sp) == transValues->gray) {
                            Write16(sp, background->gray);
                        } else if (gamma16 != nullptr) {
                            Write16(sp, Lookup16(gamma16, sp, gammaShift));
                        }
                    }
                    break;
                }
                default: break;
            }
            break;

        case kPngColorTypeRgb:
            if (info->bit_depth == 8) {
                std::uint8_t* sp = row;
                for (std::uint32_t i = 0; i < width; ++i, sp += 3) {
                    if (sp[0] == transValues->red && sp[1] == transValues->green && sp[2] == transValues->blue) {
                        sp[0] = static_cast<std::uint8_t>(background->red);
                        sp[1] = static_cast<std::uint8_t>(background->green);
                        sp[2] = static_cast<std::uint8_t>(background->blue);
                    } else if (gammaTable != nullptr) {
                        sp[0] = gammaTable[sp[0]];
                        sp[1] = gammaTable[sp[1]];
                        sp[2] = gammaTable[sp[2]];
                    }
                }
            } else {
                std::uint8_t* sp = row;
                for (std::uint32_t i = 0; i < width; ++i, sp += 6) {
                    if (Read16(sp) == transValues->red && Read16(sp + 2) == transValues->green &&
                        Read16(sp + 4) == transValues->blue) {
                        Write16(sp, background->red);
                        Write16(sp + 2, background->green);
                        Write16(sp + 4, background->blue);
                    } else if (gamma16 != nullptr) {
                        Write16(sp, Lookup16(gamma16, sp, gammaShift));
                        Write16(sp + 2, Lookup16(gamma16, sp + 2, gammaShift));
                        Write16(sp + 4, Lookup16(gamma16, sp + 4, gammaShift));
                    }
                }
            }
            break;

        case kPngColorTypeGrayAlpha:
            if (info->bit_depth == 8) {
                const bool gamma = gammaTo1 != nullptr && gammaFrom1 != nullptr && gammaTable != nullptr;
                const std::uint8_t* sp = row;
                std::uint8_t* dp = row;
                for (std::uint32_t i = 0; i < width; ++i, sp += 2, ++dp) {
                    const std::uint8_t a = sp[1];
                    if (a == kOpaque8) {
                        *dp = gamma ? gammaTable[*sp] : *sp;
                    } else if (a == 0) {
                        *dp = static_cast<std::uint8_t>(background->gray);
                    } else if (gamma) {
                        *dp = gammaFrom1[Composite(gammaTo1[*sp], a, background1->gray)];
                    } else {
                        *dp = Composite(*sp, a, background1->gray);
                    }
                }
            } else {
                const bool gamma = gamma16 != nullptr && gamma16From1 != nullptr && gamma16To1 != nullptr;
                const std::uint8_t* sp = row;
                std::uint8_t* dp = row;
                for (std::uint32_t i = 0; i < width; ++i, sp += 4, dp += 2) {
                    const std::uint16_t a = Read16(sp + 2);
                    if (a == kOpaque16) {
                        Write16(dp, gamma ? Lookup16(gamma16, sp, gammaShift) : Read16(sp));
                    } else if (a == 0) {
                        Write16(dp, background->gray);
                    } else if (gamma) {
                        const std::uint16_t v = Composite16(Lookup16(gamma16To1, sp, gammaShift), a, background1->gray);
                        Write16(dp, FromLinear16(gamma16From1, v, gammaShift));
                    } else {
                        Write16(dp, Composite16(Read16(sp), a, background1->gray));
                    }
                }
            }
            break;

        case kPngColorTypeRgbAlpha:
            if (info->bit_depth == 8) {
                const bool gamma = gammaTo1 != nullptr && gammaFrom1 != nullptr && gammaTable != nullptr;
                const std::uint8_t* sp = row;
                std::uint8_t* dp = row;
                for (std::uint32_t i = 0; i < width; ++i, sp += 4, dp += 3) {
                    const std::uint8_t a = sp[3];
                    if (a == kOpaque8) {
                        for (int c = 0; c < 3; ++c) {
                            dp[c] = gamma ? gammaTable[sp[c]] : sp[c];
                        }
                    } else if (a == 0) {
                        dp[0] = static_cast<std::uint8_t>(background->red);
                        dp[1] = static_cast<std::uint8_t>(background->green);
                        dp[2] = static_cast<std::uint8_t>(background->blue);
                    } else if (gamma) {
                        dp[0] = gammaFrom1[Composite(gammaTo1[sp[0]], a, background1->red)];
                        dp[1] = gammaFrom1[Composite(gammaTo1[sp[1]], a, background1->green)];
                        dp[2] = gammaFrom1[Composite(gammaTo1[sp[2]], a, background1->blue)];
                    } else {
                        dp[0] = Composite(sp[0], a, background->red);
                        dp[1] = Composite(sp[1], a, background->green);
                        dp[2] = Composite(sp[2], a, background->blue);
                    }
                }
            } else {
                const bool gamma = gamma16 != nullptr && gamma16From1 != nullptr && gamma16To1 != nullptr;
                const std::uint8_t* sp = row;
                std::uint8_t* dp = row;
                for (std::uint32_t i = 0; i < width; ++i, sp += 8, dp += 6) {
                    const std::uint16_t a = Read16(sp + 6);
                    if (a == kOpaque16) {
                        for (int c = 0; c < 6; c += 2) {
                            Write16(dp + c, gamma ? Lookup16(gamma16, sp + c, gammaShift) : Read16(sp + c));
                        }
                    } else if (a == 0) {
                        Write16(dp, background->red);
                        Write16(dp + 2, background->green);
                        Write16(dp + 4, background->blue);
                    } else if (gamma) {
                        const std::uint16_t bg[3] = {background->red, background->green, background->blue};
                        for (int c = 0; c < 3; ++c) {
                            const std::uint16_t v =
                                Composite16(Lookup16(gamma16To1, sp + 2 * c, gammaShift), a, bg[c]);
                            Write16(dp + 2 * c, FromLinear16(gamma16From1, v, gammaShift));
                        }
                    } else {
                        const std::uint16_t r = Read16(sp);
                        const std::uint16_t g = Read16(sp + 2);
                        const std::uint16_t b = Read16(sp + 4);
                        Write16(dp, Composite16(r, a, background->red));
                        Write16(dp + 2, Composite16(g, a, background->green));
                        Write16(dp + 4, Composite16(b, a, background->blue));
                    }
                }
            }
            break;

        default: break;
    }

    if ((info->color_type & kPngColorMaskAlpha) != 0) {
        info->color_type = static_cast<std::uint8_t>(info->color_type & ~kPngColorMaskAlpha);
        --info->channels;
        info->pixel_depth = static_cast<std::uint8_t>(info->channels * info->bit_depth);
        info->rowbytes = (width * info->pixel_depth + 7) >> 3;
    }
}

#if S3RE_WITH_TESTS
// --- tests ------------------------------------------------------------------------
//
// Random rows of every colour type and depth (sometimes inconsistent ones),
// the original's and ours from the same start. The tRNS colour is taken
// from a pixel of the row that is copied to a few other places (packed grey:
// any small value), alpha samples are mostly 0, opaque or random; each of
// the six tables is missing now and then (the original checks each one it
// uses); the 16-bit tables are 256 row pointers to 16 rows each, so any
// index the shift gives is in range; shifts 0..8 or anything (the hardware
// masks the count). Compared: the row with guard bytes and the row info.

namespace {

struct BackgroundCase {
    PngRowInfo info;
    std::uint8_t row[1000];
    PngColor16 colours[3];  // tRNS, background, background_1
    std::uint8_t tables[3][256];
    std::uint16_t rows16[3][16][256];
    std::uint16_t* tables16[3][256];
};

constexpr std::size_t kRowOffset = 8;

bool CompareBackground(test::Context& ctx, PngDoBackgroundFn candidate, int cases) {
    auto a = std::make_unique<BackgroundCase>();
    auto b = std::make_unique<BackgroundCase>();
    static const std::uint8_t kTypes[] = {0, 2, 3, 4, 6};
    static const std::uint8_t kDepths[] = {1, 2, 4, 8, 16};
    static const std::uint8_t kChannels[] = {1, 0, 3, 1, 2, 0, 4, 0};
    bool same = true;
    for (int i = 0; i < cases && same; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(a.get(), sizeof(BackgroundCase));
        PngRowInfo& info = a->info;
        info.color_type = rng.Chance(1, 12) ? static_cast<std::uint8_t>(rng.Below(8)) : kTypes[rng.Below(5)];
        info.bit_depth = rng.Chance(1, 12) ? static_cast<std::uint8_t>(rng.Below(20)) : kDepths[rng.Below(5)];
        info.channels = kChannels[info.color_type & 7] != 0 ? kChannels[info.color_type & 7] : 1;
        if (rng.Chance(1, 10)) {
            info.channels = static_cast<std::uint8_t>(rng.Range(1, 4));
        }
        info.pixel_depth = static_cast<std::uint8_t>(info.channels * info.bit_depth);
        info.width = rng.Chance(1, 4) ? rng.Below(10) : rng.Below(110);
        info.rowbytes = (info.width * info.pixel_depth + 7) >> 3;
        std::uint8_t* row = a->row + kRowOffset;

        // Pixels: bytes per pixel as stored (alpha types and 8/16 bits).
        const std::uint32_t depthBytes = info.bit_depth == 16 ? 2 : 1;
        const std::uint32_t samples = kChannels[info.color_type & 7] != 0 ? kChannels[info.color_type & 7] : 1;
        const std::uint32_t pixelBytes = samples * depthBytes;
        const bool wholeBytes = info.bit_depth == 8 || info.bit_depth == 16;
        PngColor16& trans = a->colours[0];
        if (wholeBytes && info.width > 0) {
            if ((info.color_type & kPngColorMaskAlpha) != 0) {
                for (std::uint32_t k = 0; k < info.width; ++k) {
                    std::uint8_t* alpha = row + k * pixelBytes + (samples - 1) * depthBytes;
                    const std::uint32_t r = rng.Below(4);
                    if (r < 2) {
                        std::memset(alpha, r == 0 ? 0 : 0xff, depthBytes);
                    }
                }
            } else if (rng.Chance(3, 4)) {
                const std::uint8_t* source = row + rng.Below(info.width) * pixelBytes;
                for (std::uint32_t n = rng.Below(info.width / 2 + 1); n > 0; --n) {
                    std::memmove(row + rng.Below(info.width) * pixelBytes, source, pixelBytes);
                }
                const auto sample = [&](std::uint32_t c) -> std::uint16_t {
                    const std::uint8_t* p = source + (c < samples ? c : 0) * depthBytes;
                    return static_cast<std::uint16_t>(depthBytes == 2 ? (p[0] << 8) | p[1] : p[0]);
                };
                trans.red = sample(0);
                trans.green = sample(1);
                trans.blue = sample(2);
                trans.gray = sample(0);
            }
        } else if (info.bit_depth < 8 && rng.Chance(3, 4)) {
            trans.gray = static_cast<std::uint16_t>(rng.Below(1u << info.bit_depth));
        }
        // Backgrounds of the image's range half the time.
        for (int c = 1; c < 3; ++c) {
            if (rng.Chance(1, 2)) {
                const std::uint32_t limit = info.bit_depth < 16 ? (1u << (info.bit_depth & 15)) : 0x10000;
                a->colours[c].gray = static_cast<std::uint16_t>(rng.Below(limit));
            }
        }
        const bool noBackground = rng.Chance(1, 20);
        const bool noTrans = (info.color_type & kPngColorMaskAlpha) != 0 && rng.Chance(1, 10);
        bool noTable[3];
        bool noTable16[3];
        for (int k = 0; k < 3; ++k) {
            noTable[k] = rng.Chance(1, 5);
            noTable16[k] = rng.Chance(1, 5);
        }
        const std::int32_t shift = rng.Chance(1, 8) ? static_cast<std::int32_t>(rng.Next32()) : rng.Range(0, 8);
        *b = *a;
        for (BackgroundCase* c : {a.get(), b.get()}) {
            for (int t = 0; t < 3; ++t) {
                for (int k = 0; k < 256; ++k) {
                    c->tables16[t][k] = c->rows16[t][k % 16];
                }
            }
        }
        for (int run = 0; run < 2; ++run) {
            BackgroundCase& c = run == 0 ? *a : *b;
            const auto table = [&](int k) -> const std::uint8_t* { return noTable[k] ? nullptr : c.tables[k]; };
            const auto table16 = [&](int k) -> std::uint16_t** { return noTable16[k] ? nullptr : c.tables16[k]; };
            (run == 0 ? Original_png_do_background : candidate)(
                &c.info, c.row + kRowOffset, noTrans ? nullptr : &c.colours[0], noBackground ? nullptr : &c.colours[1],
                &c.colours[2], table(0), table(1), table(2), table16(0), table16(1), table16(2), shift);
        }
        same = S3RE_EXPECT_MEM_EQ(a->row, b->row, sizeof(a->row));
        same &= S3RE_EXPECT_MEM_EQ(&a->info, &b->info, sizeof(a->info));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: colour type %u, depth %u, width %u, shift %d", i,
                     b->info.color_type, b->info.bit_depth, b->info.width, shift);
        }
    }
    return same;
}

// Wrong: 8-bit RGBA composites over background_1 also without gamma tables.
void __cdecl WrongBackground(PngRowInfo* info, std::uint8_t* row, const PngColor16* transValues,
                             const PngColor16* background, const PngColor16* background1,
                             const std::uint8_t* gammaTable, const std::uint8_t* gammaFrom1,
                             const std::uint8_t* gammaTo1, std::uint16_t** gamma16, std::uint16_t** gamma16From1,
                             std::uint16_t** gamma16To1, std::int32_t gammaShift) {
    const bool rgba8 = info->color_type == kPngColorTypeRgbAlpha && info->bit_depth == 8 && background != nullptr &&
                       transValues != nullptr && (gammaTo1 == nullptr || gammaFrom1 == nullptr || gammaTable == nullptr);
    png_do_background(info, row, transValues, rgba8 ? background1 : background, background1, gammaTable, gammaFrom1,
                      gammaTo1, gamma16, gamma16From1, gamma16To1, gammaShift);
}

}  // namespace

S3RE_TEST(PngBackground_MatchOriginal) {
    CompareBackground(ctx, &png_do_background, 30000);
}

S3RE_TEST(PngBackground_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareBackground(probe, &WrongBackground, 30000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::thirdparty

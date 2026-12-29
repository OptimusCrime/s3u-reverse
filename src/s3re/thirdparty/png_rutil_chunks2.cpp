// libpng 1.0.2's remaining chunk handlers (pngrutil.c) and png_set_pCAL
// (pngset.c), statically linked into S3.EXE (re/picture_code.md). Like the
// handlers in png_rutil_chunks.cpp: cdecl (png_ptr, info_ptr, length), the
// CRC checks (png_crc_read / png_crc_finish, inlined in the original) called.
//
// png_handle_cHRM (0x005abd00): the white point and primaries, eight values
//   of 100000 times the chromaticity. Each (x, y) pair is checked as soon as
//   it is read (x, y >= 0, <= 0.8, x + y <= 1); a bad pair skips the rest.
//   With sRGB present, values more than 0.001 from sRGB's are only reported
//   (a warning and two lines on stderr), else png_set_cHRM.
// png_handle_sRGB (0x005ac920): the rendering intent (0..3); warns when an
//   earlier gAMA (png->gamma) isn't 0.45 or a cHRM isn't sRGB's, then
//   png_set_sRGB_gAMA_and_cHRM.
// png_handle_zTXt (0x005aeec0): keyword, compression byte and the deflated
//   text, inflated through png->zstream into png->zbuf pieces and gathered in
//   one png_malloc block (keyword, 0, text); a decoding error keeps what was
//   decoded and appends "Error decoding zTXt chunk"; an unknown method byte
//   puts that message in place of the text. png_set_text.
// png_handle_pCAL (0x005ae430): purpose, X0, X1, equation type, parameter
//   count, units and the parameter strings; png_set_pCAL.
// png_set_pCAL (0x005b1750): copies purpose, units and each parameter into
//   png_malloc blocks (the parameter array null-terminated) and sets the
//   pCAL bit (0x400).
//
// Quirks kept (all libpng 1.0.2's): cHRM's missing-IHDR message says "sBIT";
// cHRM's blue point is compared with the float 0.8f, the others with the
// double 0.8; cHRM and sRGB read info_ptr->valid without a null check once
// the data is valid (a crash in both); sRGB's gamma check reads png->gamma,
// not the info's; zTXt's message length is computed from pointers into
// different blocks (key + length - 1 - text), so the copy can be short or
// up to 27 bytes (one past the message's terminator); a deflate stream that
// runs out of input before producing anything leaves key and text near null
// and png_set_text crashes (not tested).

#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "log.h"
#include "system/compiler.h"
#include "thirdparty/png_calls.h"
#include "thirdparty/png_struct.h"
#include "msvc6/format.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::msvc6

namespace s3re::thirdparty {

using ChunkHandlerFn = void(__cdecl*)(PngStruct* png, PngInfo* info, std::uint32_t length);

void __cdecl png_handle_cHRM(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_sRGB(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_zTXt(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_pCAL(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_set_pCAL(PngStruct* png, PngInfo* info, char* purpose, std::int32_t x0, std::int32_t x1,
                          std::int32_t type, std::int32_t nparams, char* units, char** params);

S3RE_HOOK(0x005abd00, png_handle_cHRM, decltype(&png_handle_cHRM), Original_png_handle_cHRM, png_handle_cHRM);
S3RE_HOOK(0x005ac920, png_handle_sRGB, decltype(&png_handle_sRGB), Original_png_handle_sRGB, png_handle_sRGB);
S3RE_HOOK(0x005aeec0, png_handle_zTXt, decltype(&png_handle_zTXt), Original_png_handle_zTXt, png_handle_zTXt);
S3RE_HOOK(0x005ae430, png_handle_pCAL, decltype(&png_handle_pCAL), Original_png_handle_pCAL, png_handle_pCAL);
using SetPcalFn = decltype(&png_set_pCAL);
S3RE_HOOK(0x005b1750, png_set_pCAL, SetPcalFn, Original_png_set_pCAL, png_set_pCAL);

namespace {

constexpr std::uintptr_t kPngCrcFinish = 0x005aa930;
constexpr std::uintptr_t kPngCrcRead = 0x005aa900;
constexpr std::uintptr_t kPngSetChrm = 0x005b1590;
constexpr std::uintptr_t kPngSetSrgb = 0x005b1920;  // png_set_sRGB_gAMA_and_cHRM
constexpr std::uintptr_t kPngSetText = 0x005b19a0;
constexpr std::uintptr_t kPngSetPcal = 0x005b1750;
constexpr std::uintptr_t kInflate = 0x005aa4a0;
constexpr std::uintptr_t kInflateReset = 0x005aa270;
constexpr std::uint32_t kPngInfoPcal = 0x0400;
constexpr std::uint32_t kChrmLength = 32;
constexpr std::uint32_t kSrgbLength = 1;
constexpr std::int32_t kSrgbIntents = 4;
constexpr std::int32_t kSrgbGammaTimes100000 = 45000;
constexpr std::int32_t kZPartialFlush = 1;
constexpr std::int32_t kZOk = 0;
constexpr std::int32_t kZStreamEnd = 1;
constexpr std::uint32_t kZtxtMessageSize = 26;  // sizeof "Error decoding zTXt chunk"
constexpr std::uint32_t kPcalFixedBytes = 12;   // the purpose's 0, X0, X1, type, count, a byte of units
constexpr std::uint8_t kPcalEquationTypes = 4;  // linear, base-e, arbitrary base, hyperbolic

// The chromaticities of sRGB (float constants 0x65c5f0..0x65c5cc) and the
// tolerance (the double 0.001 at 0x65c5e8) of the cHRM / sRGB checks.
constexpr float kSrgbChromaticities[8] = {0.3127f, 0.329f, 0.64f, 0.33f, 0.3f, 0.6f, 0.15f, 0.06f};
constexpr double kChrmTolerance = 0.001;
constexpr double kChrmLimit = 0.8;          // 0x65c5f8 (double)
constexpr float kChrmBlueLimit = 0.8f;      // 0x65c5f4 (float)

void Error(PngStruct* png, const char* message) {
    S3RE_CALL(calls::kPngError, png_error)(png, message);
}

void Warning(PngStruct* png, const char* message) {
    S3RE_CALL(calls::kPngWarning, png_warning)(png, message);
}

bool CrcFinish(PngStruct* png, std::uint32_t skip) {
    return S3RE_CALL(kPngCrcFinish, png_crc_finish)(png, skip) != 0;
}

void CrcRead(PngStruct* png, std::uint8_t* buffer, std::uint32_t length) {
    S3RE_CALL(kPngCrcRead, png_crc_read)(png, buffer, length);
}

void SkipChunk(PngStruct* png, std::uint32_t length, const char* message) {
    Warning(png, message);
    CrcFinish(png, length);
}

std::uint32_t Uint32(const std::uint8_t* b) {  // png_get_uint_32, inlined
    return (((((static_cast<std::uint32_t>(b[0]) << 8) + b[1]) << 8) + b[2]) << 8) + b[3];
}

bool HasInfo(const PngInfo* info, std::uint32_t valid) {
    return info != nullptr && (info->valid & valid) != 0;
}

// The CRT's _ftol (0x61fe98): truncation through a 64-bit integer, EAX the
// low dword (NaN and values outside the int64 range give 0).
std::int32_t Ftol(double value) {
    if (!(value > -9223372036854775808.0 && value < 9223372036854775808.0)) {
        return 0;
    }
    return static_cast<std::int32_t>(static_cast<std::int64_t>(value));
}

// A chromaticity as cHRM reads it: fild of the 32-bit value times 1e-5f,
// rounded to double (x87 at 53 bits), stored as a float.
float ReadChromaticity(PngStruct* png) {
    std::uint8_t buf[4];
    CrcRead(png, buf, 4);
    return static_cast<float>(static_cast<double>(Uint32(buf)) * static_cast<double>(game::g_pngGammaScale.get()));
}

// (x, y) inside what cHRM accepts: both in [0, limit], x + y <= 1 (the sum
// rounded to double, as on the x87; NaN never occurs, the values are >= 0).
bool ValidPoint(float x, float y, double limit) {
    return !(x < 0.0f) && !(static_cast<double>(x) > limit) && !(y < 0.0f) && !(static_cast<double>(y) > limit) &&
           !(static_cast<double>(y) + static_cast<double>(x) > 1.0);
}

bool FarFromSrgb(float value, int k) {
    return std::fabs(static_cast<double>(value) - static_cast<double>(kSrgbChromaticities[k])) > kChrmTolerance;
}

// memcpy as MSVC 6 inlines it: rep movsd, then rep movsb.
void CopyBytes(void* dst, const void* src, std::uint32_t count) {
    CopyDwordsUpwards(dst, src, count / 4);
    CopyBytesUpwards(static_cast<std::uint8_t*>(dst) + (count & ~3u), static_cast<const std::uint8_t*>(src) + (count & ~3u),
                     count % 4);
}

// A copy of a C string in a png_malloc block (strlen + 1 bytes), stored
// through `slot` before the copy (the order matters when a block aliases).
void CopyStringTo(PngStruct* png, char** slot, const char* text) {
    const std::uint32_t size = static_cast<std::uint32_t>(std::strlen(text)) + 1;
    *slot = static_cast<char*>(S3RE_CALL(calls::kPngMalloc, png_malloc)(png, size));
    CopyBytes(*slot, text, size);
}

}  // namespace

// Purpose: The chromaticities of the image's white point and primaries.
void __cdecl png_handle_cHRM(PngStruct* png, PngInfo* info, std::uint32_t length) {
    namespace t = game::texts;
    if ((png->mode & kPngHaveIhdr) == 0) {
        Error(png, t::kPngSbitMissingIhdr);  // (1.0.2's copy-paste: "before sBIT")
    } else if ((png->mode & kPngHaveIdat) != 0) {
        SkipChunk(png, length, t::kPngChrmAfterIdat);
        return;
    } else if ((png->mode & kPngHavePlte) != 0) {
        Warning(png, t::kPngChrmMissingPlte);  // should be an error, but can be coped with
    } else if (HasInfo(info, kPngInfoChrm) && (info->valid & kPngInfoSrgb) == 0) {
        SkipChunk(png, length, t::kPngChrmDuplicate);
        return;
    }
    if (length != kChrmLength) {
        SkipChunk(png, length, t::kPngChrmLength);
        return;
    }

    const float whiteX = ReadChromaticity(png);
    const float whiteY = ReadChromaticity(png);
    if (!ValidPoint(whiteX, whiteY, kChrmLimit)) {
        SkipChunk(png, 24, t::kPngChrmWhite);
        return;
    }
    const float redX = ReadChromaticity(png);
    const float redY = ReadChromaticity(png);
    if (!ValidPoint(redX, redY, kChrmLimit)) {
        SkipChunk(png, 16, t::kPngChrmRed);
        return;
    }
    const float greenX = ReadChromaticity(png);
    const float greenY = ReadChromaticity(png);
    if (!ValidPoint(greenX, greenY, kChrmLimit)) {
        SkipChunk(png, 8, t::kPngChrmGreen);
        return;
    }
    const float blueX = ReadChromaticity(png);
    const float blueY = ReadChromaticity(png);
    if (!ValidPoint(blueX, blueY, static_cast<double>(kChrmBlueLimit))) {
        SkipChunk(png, 0, t::kPngChrmBlue);
        return;
    }
    if (CrcFinish(png, 0)) {
        return;
    }

    if ((info->valid & kPngInfoSrgb) != 0) {  // (info not checked for null)
        const float values[8] = {whiteX, whiteY, redX, redY, greenX, greenY, blueX, blueY};
        for (int k = 0; k < 8; ++k) {
            if (FarFromSrgb(values[k], k)) {
                Warning(png, t::kPngChrmWithSrgb);
                const auto fprintf = S3RE_CALL(calls::kFprintf, msvc6::HostCrt_Fprintf);
                fprintf(&game::g_crtStderr, t::kPngChrmPrintWhiteRed, static_cast<double>(whiteX),
                        static_cast<double>(whiteY), static_cast<double>(redX), static_cast<double>(redY));
                fprintf(&game::g_crtStderr, t::kPngChrmPrintGreenBlue, static_cast<double>(greenX),
                        static_cast<double>(greenY), static_cast<double>(blueX), static_cast<double>(blueY));
                return;
            }
        }
        return;
    }
    S3RE_CALL(kPngSetChrm, png_set_cHRM)(png, info, whiteX, whiteY, redX, redY, greenX, greenY, blueX, blueY);
}

// Purpose: The image is sRGB: stores the rendering intent with sRGB's gamma
// and chromaticities.
void __cdecl png_handle_sRGB(PngStruct* png, PngInfo* info, std::uint32_t length) {
    namespace t = game::texts;
    if ((png->mode & kPngHaveIhdr) == 0) {
        Error(png, t::kPngSrgbMissingIhdr);
    } else if ((png->mode & kPngHaveIdat) != 0) {
        SkipChunk(png, length, t::kPngSrgbAfterIdat);
        return;
    } else if ((png->mode & kPngHavePlte) != 0) {
        Warning(png, t::kPngSrgbOutOfPlace);  // should be an error, but can be coped with
    } else if (HasInfo(info, kPngInfoSrgb)) {
        SkipChunk(png, length, t::kPngSrgbDuplicate);
        return;
    }
    if (length != kSrgbLength) {
        SkipChunk(png, length, t::kPngSrgbLength);
        return;
    }
    std::uint8_t buf[1];
    CrcRead(png, buf, kSrgbLength);
    if (CrcFinish(png, 0)) {
        return;
    }
    const std::int32_t intent = buf[0];
    if (intent >= kSrgbIntents) {
        Warning(png, t::kPngSrgbUnknownIntent);
        return;
    }
    // (info not checked for null; png->gamma is compared, not the info's.)
    if ((info->valid & kPngInfoGama) != 0 &&
        Ftol(static_cast<double>(png->gamma) * 100000.0 + 0.5) != kSrgbGammaTimes100000) {
        Warning(png, t::kPngGamaWithSrgb);
        S3RE_CALL(calls::kFprintf, msvc6::HostCrt_Fprintf)(
            &game::g_crtStderr, t::kPngSrgbPrintGamma, static_cast<double>(png->gamma));
    }
    if ((info->valid & kPngInfoChrm) != 0) {
        for (int k = 0; k < 8; ++k) {
            if (FarFromSrgb(info->chrm[k], k)) {
                Warning(png, t::kPngChrmWithSrgb);
                break;
            }
        }
    }
    S3RE_CALL(kPngSetSrgb, png_set_sRGB_gAMA_and_cHRM)(png, info, intent);
}

// Purpose: A compressed text chunk (keyword and deflated text), kept
// uncompressed in the info's text list.
void __cdecl png_handle_zTXt(PngStruct* png, PngInfo* info, std::uint32_t length) {
    namespace t = game::texts;
    std::int32_t compression = kPngTextCompressionNone;
    if ((png->mode & kPngHaveIhdr) == 0) {
        Error(png, t::kPngZtxtMissingIhdr);
    }
    if ((png->mode & kPngHaveIdat) != 0) {
        png->mode |= kPngAfterIdat;
    }
    const auto malloc = S3RE_CALL(calls::kPngMalloc, png_malloc);
    const auto free = S3RE_CALL(calls::kPngFree, game::png_free);
    void* const chunk = malloc(png, length + 1);  // the keyword's characters, then compressed bytes
    const auto* const chunkBytes = static_cast<std::uint8_t*>(chunk);
    CrcRead(png, static_cast<std::uint8_t*>(chunk), length);
    char* key = static_cast<char*>(chunk);
    if (CrcFinish(png, 0)) {
        free(png, key);
        return;
    }
    key[length] = 0;
    char* text = key;
    while (*text != 0) {  // the end of the keyword
        ++text;
    }
    // How much of the message goes into the text: key + length - 1 - to
    // (also when `to` is another block, as in the original), at most 26.
    const char* const keyBlock = key;
    const auto messageBytes = [keyBlock, length](const char* to) {
        const std::uint32_t room = static_cast<std::uint32_t>(keyBlock - to) + length - 1;
        return room > kZtxtMessageSize - 1 ? kZtxtMessageSize : room;
    };

    if (text == key + length) {
        Warning(png, t::kPngZtxtZeroLength);
    } else {
        ++text;
        compression = static_cast<std::int8_t>(*text);  // (sign-extended)
        if (compression != kPngTextCompressionZtxt) {
            char message[52];
            msvc6::Sprintf(message, t::kPngZtxtUnknownType, compression);
            Warning(png, message);
            CopyBytes(text, t::kPngZtxtError.c_str(), messageBytes(text) + 1);
        } else {
            ++text;
            ZStream& z = png->zstream;
            z.next_in = chunkBytes + (text - key);
            z.avail_in = static_cast<std::uint32_t>(key + length - text);
            z.next_out = png->zbuf;
            z.avail_out = png->zbuf_size;
            const auto keySize = static_cast<std::uint32_t>(text - key);
            std::uint32_t textSize = 0;
            char* out = nullptr;
            while (z.avail_in != 0) {
                const std::int32_t ret = S3RE_CALL(kInflate, zlib_inflate)(&z, kZPartialFlush);
                if (ret != kZOk && ret != kZStreamEnd) {
                    Warning(png, z.msg != nullptr ? z.msg : t::kPngZtxtError.c_str());
                    S3RE_CALL(kInflateReset, zlib_inflateReset)(&z);
                    z.avail_in = 0;
                    if (out == nullptr) {
                        textSize = keySize + kZtxtMessageSize + 1;
                        out = static_cast<char*>(malloc(png, textSize));
                        CopyBytes(out, key, keySize);
                    }
                    out[textSize - 1] = 0;
                    CopyBytes(out + keySize, t::kPngZtxtError.c_str(), messageBytes(out) + 1);
                    break;
                }
                if (z.avail_out != 0 && ret != kZStreamEnd) {
                    continue;
                }
                const std::uint32_t produced = png->zbuf_size - z.avail_out;
                if (out == nullptr) {
                    out = static_cast<char*>(malloc(png, produced + 1 + keySize));
                    CopyBytes(out + keySize, png->zbuf, produced);
                    CopyBytes(out, key, keySize);
                    textSize = produced + keySize;
                } else {
                    char* const grown = static_cast<char*>(malloc(png, produced + 1 + textSize));
                    CopyBytes(grown, out, textSize);
                    free(png, out);
                    out = grown;
                    CopyBytes(out + textSize, png->zbuf, png->zbuf_size - z.avail_out);
                    textSize += png->zbuf_size - z.avail_out;
                }
                out[textSize] = 0;
                if (ret == kZStreamEnd) {
                    break;
                }
                z.next_out = png->zbuf;
                z.avail_out = png->zbuf_size;
            }
            S3RE_CALL(kInflateReset, zlib_inflateReset)(&z);
            z.avail_in = 0;
            free(png, key);
            key = out;
            text = out + keySize;
        }
    }

    auto* const entry = static_cast<PngText*>(malloc(png, sizeof(PngText)));
    entry->compression = compression;
    entry->key = key;
    entry->text = text;
    S3RE_CALL(kPngSetText, png_set_text)(png, info, entry, 1);
    free(png, entry);
}

// Purpose: The pixel calibration chunk: purpose, value range, equation type
// and its parameters, as strings.
void __cdecl png_handle_pCAL(PngStruct* png, PngInfo* info, std::uint32_t length) {
    namespace t = game::texts;
    if ((png->mode & kPngHaveIhdr) == 0) {
        Error(png, t::kPngPcalMissingIhdr);
    } else if ((png->mode & kPngHaveIdat) != 0) {
        SkipChunk(png, length, t::kPngPcalAfterIdat);
        return;
    } else if (HasInfo(info, kPngInfoPcal)) {
        SkipChunk(png, length, t::kPngPcalDuplicate);
        return;
    }
    const auto malloc = S3RE_CALL(calls::kPngMalloc, png_malloc);
    const auto free = S3RE_CALL(calls::kPngFree, game::png_free);
    void* const chunk = malloc(png, length + 1);  // texts and binary fields
    const auto* const chunkBytes = static_cast<std::uint8_t*>(chunk);
    CrcRead(png, static_cast<std::uint8_t*>(chunk), length);
    char* const purpose = static_cast<char*>(chunk);
    if (CrcFinish(png, 0)) {
        free(png, purpose);
        return;
    }
    char* const end = purpose + length;
    *end = 0;
    char* buf = purpose;
    while (*buf != 0) {
        ++buf;
    }
    if (end <= buf + kPcalFixedBytes) {
        Warning(png, t::kPngPcalInvalid);
        free(png, purpose);
        return;
    }
    const std::uint8_t* const fixed = chunkBytes + (buf - purpose);
    const std::uint32_t x0 = Uint32(fixed + 1);
    const std::uint32_t x1 = Uint32(fixed + 5);
    const std::uint8_t type = fixed[9];
    const std::uint8_t nparams = fixed[10];
    char* const units = buf + 11;
    // Linear: 2 parameters, base-e and arbitrary-base exponential: 3,
    // hyperbolic: 4. Unknown types pass with a warning.
    static constexpr std::uint8_t kParamsOfType[kPcalEquationTypes] = {2, 3, 3, 4};
    if (type < kPcalEquationTypes && nparams != kParamsOfType[type]) {
        Warning(png, t::kPngPcalBadParams);
        free(png, purpose);
        return;
    }
    if (type >= kPcalEquationTypes) {
        Warning(png, t::kPngPcalUnknownType);
    }
    buf = units;
    while (*buf != 0) {
        ++buf;
    }
    char** const params = static_cast<char**>(malloc(png, nparams * static_cast<std::uint32_t>(sizeof(char*))));
    for (std::int32_t i = 0; i < nparams; ++i) {
        ++buf;  // past the previous string's 0
        params[i] = buf;
        while (*buf != 0 && buf <= end) {
            ++buf;
        }
        if (buf > end) {
            Warning(png, t::kPngPcalInvalid);
            free(png, purpose);
            free(png, params);
            return;
        }
    }
    S3RE_CALL(kPngSetPcal, png_set_pCAL)(png, info, purpose, static_cast<std::int32_t>(x0),
                                         static_cast<std::int32_t>(x1), type, nparams, units, params);
    free(png, purpose);
    free(png, params);
}

// Purpose: Stores the pixel calibration in the info structure (copies of
// all its strings).
void __cdecl png_set_pCAL(PngStruct* png, PngInfo* info, char* purpose, std::int32_t x0, std::int32_t x1,
                          std::int32_t type, std::int32_t nparams, char* units, char** params) {
    if (png == nullptr || info == nullptr) {
        return;
    }
    CopyStringTo(png, &info->pcal_purpose, purpose);
    info->pcal_X0 = x0;
    info->pcal_type = static_cast<std::uint8_t>(type);
    info->pcal_nparams = static_cast<std::uint8_t>(nparams);
    info->pcal_X1 = x1;
    CopyStringTo(png, &info->pcal_units, units);
    info->pcal_params =
        static_cast<char**>(S3RE_CALL(calls::kPngMalloc, png_malloc)(png, (static_cast<std::uint32_t>(nparams) + 1) * sizeof(char*)));
    info->pcal_params[nparams] = nullptr;
    for (std::int32_t i = 0; i < nparams; ++i) {
        CopyStringTo(png, &info->pcal_params[i], params[i]);
    }
    info->valid |= kPngInfoPcal;
}

}  // namespace s3re::thirdparty

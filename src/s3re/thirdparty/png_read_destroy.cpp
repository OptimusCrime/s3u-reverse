// libpng 1.0.2's teardown of a read struct (pngread.c, png.c), statically
// linked into S3.EXE (re/picture_code.md). All cdecl.
//
// png_info_destroy (0x005a4f60): (png_ptr, info_ptr): frees the texts' keys
//   and the text array, the pCAL purpose, units and parameters, then clears
//   the info structure (png_info_init).
// png_read_destroy (0x005a5b90): (png_ptr, info_ptr, end_info_ptr): destroys
//   both infos, frees every buffer and table of the read struct (the palette,
//   tRNS and hIST only when the struct allocated them), ends the inflate
//   stream and clears the struct, keeping its jmp_buf, error and warning
//   callbacks and error pointer.
// png_destroy_read_struct (0x005a5b00): (&png_ptr, &info_ptr, &end_info_ptr):
//   png_read_destroy, then the structures themselves; the pointers are set to
//   null.

#include "hooks.h"
#include "thirdparty/png_calls.h"
#include "thirdparty/png_struct.h"

#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace s3re::thirdparty {

void __cdecl png_info_destroy(PngStruct* png, PngInfo* info);
void __cdecl png_read_destroy(PngStruct* png, PngInfo* info, PngInfo* endInfo);
void __cdecl png_destroy_read_struct(PngStruct** png, PngInfo** info, PngInfo** endInfo);

using InfoDestroyFn = decltype(&png_info_destroy);
S3RE_HOOK(0x005a4f60, png_info_destroy, InfoDestroyFn, Original_png_info_destroy, png_info_destroy);
using ReadDestroyFn = decltype(&png_read_destroy);
S3RE_HOOK(0x005a5b90, png_read_destroy, ReadDestroyFn, Original_png_read_destroy, png_read_destroy);
using DestroyReadStructFn = decltype(&png_destroy_read_struct);
S3RE_HOOK(0x005a5b00, png_destroy_read_struct, DestroyReadStructFn, Original_png_destroy_read_struct,
          png_destroy_read_struct);

namespace {

constexpr std::uintptr_t kPngInfoDestroy = 0x005a4f60;
constexpr std::uintptr_t kPngReadDestroy = 0x005a5b90;
constexpr std::uintptr_t kPngDestroyStruct = 0x005aa050;
constexpr std::uintptr_t kPngZfree = 0x005a4ea0;
constexpr std::uintptr_t kInflateEnd = 0x005aa2c0;
constexpr std::uint32_t kPngFlagFreePalette = 0x1000;

void Free(PngStruct* png, void* block) {
    S3RE_CALL(calls::kPngFree, game::png_free)(png, block);
}

}  // namespace

// Purpose: Frees what an info structure owns (texts, pCAL) and clears it.
void __cdecl png_info_destroy(PngStruct* png, PngInfo* info) {
    if (info->text != nullptr) {
        auto* const texts = static_cast<PngText*>(info->text);
        for (std::int32_t i = 0; i < info->num_text; ++i) {
            Free(png, texts[i].key);  // the key's block holds the text too
        }
        Free(png, info->text);
    }
    Free(png, info->pcal_purpose);
    Free(png, info->pcal_units);
    if (info->pcal_params != nullptr) {
        for (std::int32_t i = 0; i < info->pcal_nparams; ++i) {
            Free(png, info->pcal_params[i]);
        }
        Free(png, info->pcal_params);
    }
    std::memset(info, 0, sizeof(PngInfo));  // png_info_init
}

// Purpose: Frees everything a read struct owns and clears it (keeping the
// error handling).
void __cdecl png_read_destroy(PngStruct* png, PngInfo* info, PngInfo* endInfo) {
    const auto infoDestroy = S3RE_CALL(kPngInfoDestroy, png_info_destroy);
    if (info != nullptr) {
        infoDestroy(png, info);
    }
    if (endInfo != nullptr) {
        infoDestroy(png, endInfo);
    }
    Free(png, png->zbuf);
    Free(png, png->row_buf);
    Free(png, png->prev_row);
    Free(png, png->palette_lookup);
    Free(png, png->dither_index);
    Free(png, png->gamma_table);
    Free(png, png->gamma_from_1);
    Free(png, png->gamma_to_1);
    if ((png->flags & kPngFlagFreePalette) != 0) {
        S3RE_CALL(kPngZfree, png_zfree)(png, png->palette);
    }
    if ((png->flags & kPngFlagFreeTrans) != 0) {
        Free(png, png->trans);
    }
    if ((png->flags & kPngFlagFreeHist) != 0) {
        Free(png, png->hist);
    }
    // The 16-bit gamma tables: 1 << (8 - gamma_shift) rows each.
    for (std::uint16_t** const table : {png->gamma_16_table, png->gamma_16_from_1, png->gamma_16_to_1}) {
        if (table != nullptr) {
            const std::int32_t rows = static_cast<std::int32_t>(1u << ((8 - png->gamma_shift) & 31));  // (x86 shift count)
            for (std::int32_t i = 0; i < rows; ++i) {
                Free(png, table[i]);
            }
        }
        Free(png, table);
    }
    Free(png, png->time_buffer);
    S3RE_CALL(kInflateEnd, zlib_inflateEnd)(&png->zstream);
    Free(png, png->save_buffer);

    // Clear the struct but its jmp_buf, callbacks and error pointer.
    std::uint8_t jmpbuf[sizeof(png->jmpbuf)];
    std::memcpy(jmpbuf, png->jmpbuf, sizeof(jmpbuf));
    const PngMessageFn errorFn = png->error_fn;
    const PngMessageFn warningFn = png->warning_fn;
    void* const errorPtr = png->error_ptr;
    std::memset(png, 0, sizeof(PngStruct));
    png->error_fn = errorFn;
    png->warning_fn = warningFn;
    png->error_ptr = errorPtr;
    std::memcpy(png->jmpbuf, jmpbuf, sizeof(jmpbuf));
}

// Purpose: Frees a read struct and its info structures (PaintLib, after
// decoding or on an error).
void __cdecl png_destroy_read_struct(PngStruct** pngPtr, PngInfo** infoPtr, PngInfo** endInfoPtr) {
    PngStruct* const png = pngPtr != nullptr ? *pngPtr : nullptr;
    PngInfo* const info = infoPtr != nullptr ? *infoPtr : nullptr;
    PngInfo* const endInfo = endInfoPtr != nullptr ? *endInfoPtr : nullptr;
    S3RE_CALL(kPngReadDestroy, png_read_destroy)(png, info, endInfo);
    const auto destroy = S3RE_CALL(kPngDestroyStruct, png_destroy_struct);
    if (info != nullptr) {
        Free(png, info->text);
        destroy(info);
        *infoPtr = nullptr;
    }
    if (endInfo != nullptr) {
        Free(png, endInfo->text);
        destroy(endInfo);
        *endInfoPtr = nullptr;
    }
    if (png != nullptr) {
        destroy(png);
        *pngPtr = nullptr;
    }
}

}  // namespace s3re::thirdparty

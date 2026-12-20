#pragma once

// S3.EXE functions that our libpng / zlib replacements call: the statically
// linked C runtime and the libpng functions themselves. Calls go through the
// S3.EXE address (they land in our replacement through its hook), so tests
// can stub them and the counting thunk sees them. All cdecl.

#include "game/call.h"

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {
// Our C runtime replacements called here (S3RE_CALL, game/call.h):
// msvc6/crt_heap.cpp, host_crt_heap.cpp, crt_support.cpp. HostCrt_Free
// and Crt_longjmp are naked functions, called with an explicit type.
void* __cdecl Crt_Malloc(std::uint32_t size);
void __cdecl HostCrt_Free(void* block);
void* __cdecl HostCrt_Calloc(std::uint32_t count, std::uint32_t size);
void Crt_longjmp();
// The host's stdio (msvc6/host_crt_stdio.cpp); the callers pass FILE as void*.
struct Msvc6File;
std::int32_t __cdecl HostCrt_Fprintf(Msvc6File* file, const char* format, ...);
std::uint32_t __cdecl HostCrt_Fread(void* buffer, std::uint32_t size, std::uint32_t count, Msvc6File* file);
}  // namespace s3re::msvc6

namespace s3re::game {
// png_free shares its code with another function and is registered in
// game/framework/misc_helpers.cpp with that function's type (returns EAX).
std::uint32_t __cdecl png_free(const void* a, void* b);
}  // namespace s3re::game

namespace s3re::thirdparty {

struct PngStruct;
struct PngInfo;
struct PngRowInfo;
struct PngColor;
struct PngColor8;
struct PngColor16;
struct PngText;
struct ZStream;
struct InflateBlocks;
struct InflateCodes;
struct InflateHuft;
using ZCheckFunc = std::uint32_t(__cdecl*)(std::uint32_t check, const std::uint8_t* buffer, std::uint32_t length);  // as png_struct.h

// Our libpng / zlib replacements, called through S3RE_CALL (game/call.h;
// defined in thirdparty/png_*.cpp and zlib_*.cpp).
void __cdecl png_build_gamma_table(PngStruct* png);
void __cdecl png_calculate_crc(PngStruct* png, std::uint8_t* data, std::uint32_t length);
void __cdecl png_chunk_error(PngStruct* png, const char* message);
void __cdecl png_chunk_warning(PngStruct* png, const char* message);
void __cdecl png_combine_row(PngStruct* png, std::uint8_t* row, std::int32_t mask);
std::int32_t __cdecl png_crc_finish(PngStruct* png, std::uint32_t skip);
void __cdecl png_crc_read(PngStruct* png, std::uint8_t* data, std::uint32_t length);
PngInfo* __cdecl png_create_info_struct(PngStruct* png);
void* __cdecl png_create_struct(std::int32_t type);
void __cdecl png_destroy_read_struct(PngStruct** pngPtr, PngInfo** infoPtr, PngInfo** endInfoPtr);
void __cdecl png_destroy_struct(void* block);
void __cdecl png_do_background(PngRowInfo* info, std::uint8_t* row, const PngColor16* transValues,
                               const PngColor16* background, const PngColor16* background1,
                               const std::uint8_t* gammaTable, const std::uint8_t* gammaFrom1,
                               const std::uint8_t* gammaTo1, std::uint16_t** gamma16, std::uint16_t** gamma16From1,
                               std::uint16_t** gamma16To1, std::int32_t gammaShift);
void __cdecl png_do_bgr(PngRowInfo* info, std::uint8_t* row);
void __cdecl png_do_dither(PngRowInfo* info, std::uint8_t* row, const std::uint8_t* paletteLookup,
                           const std::uint8_t* ditherLookup);
void __cdecl png_do_expand(PngRowInfo* info, std::uint8_t* row, const PngColor16* trans);
void __cdecl png_do_expand_palette(PngRowInfo* info, std::uint8_t* row, const PngColor* palette, const std::uint8_t* trans,
                                   std::int32_t numTrans);
void __cdecl png_do_gamma(PngRowInfo* info, std::uint8_t* row, std::uint8_t* gammaTable, std::uint16_t** gamma16Table,
                          std::int32_t gammaShift);
void __cdecl png_do_gray_to_rgb(PngRowInfo* info, std::uint8_t* row);
void __cdecl png_do_invert(PngRowInfo* info, std::uint8_t* row);
void __cdecl png_do_packswap(PngRowInfo* info, std::uint8_t* row);
void __cdecl png_do_read_filler(PngRowInfo* info, std::uint8_t* row, std::uint32_t filler, std::uint32_t flags);
void __cdecl png_do_read_interlace(PngRowInfo* rowInfo, std::uint8_t* row, std::int32_t pass,
                                   std::uint32_t transformations);
void __cdecl png_do_read_invert_alpha(PngRowInfo* info, std::uint8_t* row);
void __cdecl png_do_read_swap_alpha(PngRowInfo* info, std::uint8_t* row);
void __cdecl png_do_read_transformations(PngStruct* png);
void __cdecl png_do_strip_filler(PngRowInfo* info, std::uint8_t* row, std::uint32_t flags);
void __cdecl png_do_swap(PngRowInfo* info, std::uint8_t* row);
void __cdecl png_do_unpack(PngRowInfo* info, std::uint8_t* row);
void __cdecl png_do_unshift(PngRowInfo* info, std::uint8_t* row, const PngColor8* sigBits);
void __cdecl png_error(PngStruct* png, const char* message);
void __cdecl png_format_buffer(PngStruct* png, char* buffer, const char* message);
std::uint32_t __cdecl png_get_IHDR(PngStruct* png, const PngInfo* info, std::uint32_t* width, std::uint32_t* height,
                                   std::int32_t* bitDepth, std::int32_t* colorType, std::int32_t* interlace,
                                   std::int32_t* compression, std::int32_t* filter);
std::uint32_t __cdecl png_get_PLTE(PngStruct* png, const PngInfo* info, PngColor** palette, std::int32_t* count);
void* __cdecl png_get_io_ptr(PngStruct* png);
std::uint32_t __cdecl png_get_uint_32(const std::uint8_t* bytes);
void __cdecl png_handle_IEND(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_IHDR(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_PLTE(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_bKGD(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_cHRM(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_gAMA(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_hIST(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_oFFs(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_pCAL(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_pHYs(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_sBIT(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_sRGB(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_tEXt(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_tIME(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_tRNS(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_unknown(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_handle_zTXt(PngStruct* png, PngInfo* info, std::uint32_t length);
void __cdecl png_info_destroy(PngStruct* png, PngInfo* info);
void __cdecl png_init_read_transformations(PngStruct* png);
void* __cdecl png_malloc(PngStruct* png, std::uint32_t size);
void* __cdecl png_memcpy_check(PngStruct*, void* dst, const void* src, std::uint32_t size);
void* __cdecl png_memset_check(PngStruct*, void* dst, std::int32_t value, std::uint32_t size);
void __cdecl png_read_data(PngStruct* png, std::uint8_t* data, std::uint32_t length);
void __cdecl png_read_destroy(PngStruct* png, PngInfo* info, PngInfo* endInfo);
void __cdecl png_read_end(PngStruct* png, PngInfo* info);
void __cdecl png_read_filter_row(PngStruct* png, PngRowInfo* rowInfo, std::uint8_t* row, const std::uint8_t* prevRow,
                                 std::int32_t filter);
void __cdecl png_read_finish_row(PngStruct* png);
void __cdecl png_read_image(PngStruct* png, std::uint8_t** image);
void __cdecl png_read_info(PngStruct* png, PngInfo* info);
void __cdecl png_read_row(PngStruct* png, std::uint8_t* row, std::uint8_t* dspRow);
void __cdecl png_read_start_row(PngStruct* png);
void __cdecl png_reset_crc(PngStruct* png);
void __cdecl png_set_IHDR(PngStruct* png, PngInfo* info, std::uint32_t width, std::uint32_t height,
                          std::int32_t bitDepth, std::int32_t colorType, std::int32_t interlace,
                          std::int32_t compression, std::int32_t filter);
void __cdecl png_set_PLTE(PngStruct* png, PngInfo* info, PngColor* palette, std::int32_t count);
void __cdecl png_set_bKGD(PngStruct* png, PngInfo* info, const PngColor16* colour);
void __cdecl png_set_bgr(PngStruct* png);
void __cdecl png_set_cHRM(PngStruct* png, PngInfo* info, double whiteX, double whiteY, double redX, double redY,
                          double greenX, double greenY, double blueX, double blueY);
void __cdecl png_set_error_fn(PngStruct* png, void* errorPtr, void* errorFn, void* warningFn);
void __cdecl png_set_expand(PngStruct* png);
void __cdecl png_set_filler(PngStruct* png, std::uint32_t filler, std::int32_t location);
void __cdecl png_set_gAMA(PngStruct* png, PngInfo* info, double gamma);
void __cdecl png_set_gray_to_rgb(PngStruct* png);
void __cdecl png_set_hIST(PngStruct* png, PngInfo* info, void* hist);
std::int32_t __cdecl png_set_interlace_handling(PngStruct* png);
void __cdecl png_set_oFFs(PngStruct* png, PngInfo* info, std::uint32_t x, std::uint32_t y, std::int32_t unit);
void __cdecl png_set_pCAL(PngStruct* png, PngInfo* info, char* purpose, std::int32_t x0, std::int32_t x1,
                          std::int32_t type, std::int32_t nparams, char* units, char** params);
void __cdecl png_set_pHYs(PngStruct* png, PngInfo* info, std::uint32_t x, std::uint32_t y, std::int32_t unit);
void __cdecl png_set_packing(PngStruct* png);
void __cdecl png_set_read_fn(PngStruct* png, void* io, void* readFn);
void __cdecl png_set_sBIT(PngStruct* png, PngInfo* info, const PngColor8* bits);
void __cdecl png_set_sRGB_gAMA_and_cHRM(PngStruct* png, PngInfo* info, std::int32_t intent);
void __cdecl png_set_strip_16(PngStruct* png);
void __cdecl png_set_tIME(PngStruct* png, PngInfo* info, const std::uint8_t* time);
void __cdecl png_set_tRNS(PngStruct* png, PngInfo* info, std::uint8_t* trans, std::int32_t count,
                          const PngColor16* values);
void __cdecl png_set_text(PngStruct* png, PngInfo* info, PngText* text, std::int32_t count);
std::int32_t __cdecl png_sig_cmp(const std::uint8_t* sig, std::uint32_t start, std::uint32_t count);
void __cdecl png_warning(PngStruct* png, const char* message);
void* __cdecl png_zalloc(void* png, std::uint32_t items, std::uint32_t size);
void __cdecl png_zfree(void* png, void* block);
std::uint32_t __cdecl zlib_crc32(std::uint32_t crc, const std::uint8_t* buffer, std::uint32_t length);
std::int32_t __cdecl zlib_huft_build(const std::uint32_t* b, std::uint32_t n, std::uint32_t s, const std::uint32_t* d,
                                     const std::uint32_t* e, InflateHuft** t, std::uint32_t* m, InflateHuft* hp,
                                     std::uint32_t* hn, std::uint32_t* v);
std::int32_t __cdecl zlib_inflate(ZStream* z, std::int32_t flush);
std::int32_t __cdecl zlib_inflateEnd(ZStream* z);
std::int32_t __cdecl zlib_inflateInit2_(ZStream* z, std::int32_t windowBits, const char* version,
                                        std::int32_t streamSize);
std::int32_t __cdecl zlib_inflateInit_(ZStream* z, const char* version, std::int32_t streamSize);
std::int32_t __cdecl zlib_inflateReset(ZStream* z);
std::int32_t __cdecl zlib_inflate_blocks(InflateBlocks* s, ZStream* z, std::int32_t r);
std::int32_t __cdecl zlib_inflate_blocks_free(InflateBlocks* s, ZStream* z);
InflateBlocks* __cdecl zlib_inflate_blocks_new(ZStream* z, ZCheckFunc check, std::uint32_t windowSize);
void __cdecl zlib_inflate_blocks_reset(InflateBlocks* s, ZStream* z, std::uint32_t* check);
std::int32_t __cdecl zlib_inflate_codes(InflateBlocks* s, ZStream* z, std::int32_t r);
void __cdecl zlib_inflate_codes_free(void* codes, ZStream* z);
InflateCodes* __cdecl zlib_inflate_codes_new(std::uint32_t bl, std::uint32_t bd, const InflateHuft* tl, const InflateHuft* td,
                                             ZStream* z);
std::int32_t __cdecl zlib_inflate_fast(std::uint32_t bl, std::uint32_t bd, const InflateHuft* tl, const InflateHuft* td,
                                       InflateBlocks* s, ZStream* z);
std::int32_t __cdecl zlib_inflate_flush(InflateBlocks* s, ZStream* z, std::int32_t r);
std::int32_t __cdecl zlib_inflate_trees_bits(std::uint32_t* c, std::uint32_t* bb, InflateHuft** tb, InflateHuft* hp,
                                             ZStream* z);
std::int32_t __cdecl zlib_inflate_trees_dynamic(std::uint32_t nl, std::uint32_t nd, std::uint32_t* c, std::uint32_t* bl,
                                                std::uint32_t* bd, InflateHuft** tl, InflateHuft** td, InflateHuft* hp,
                                                ZStream* z);
std::int32_t __cdecl zlib_inflate_trees_fixed(std::uint32_t* bl, std::uint32_t* bd, const void** tl, const void** td,
                                              ZStream*);

namespace calls {

// The C runtime (statically linked MSVC 6).
inline S3RE_CODE_CONSTANT std::uintptr_t kMalloc = S3RE_CODE(0x00621784, Crt_Malloc);
inline S3RE_CODE_CONSTANT std::uintptr_t kFree = S3RE_CODE(0x00621b7e, HostCrt_Free);
inline S3RE_CODE_CONSTANT std::uintptr_t kCalloc = S3RE_CODE(0x00622199, HostCrt_Calloc);
inline S3RE_CODE_CONSTANT std::uintptr_t kFprintf = S3RE_CODE(0x006214d6, HostCrt_Fprintf);
inline S3RE_CODE_CONSTANT std::uintptr_t kFread = S3RE_CODE(0x0062166d, HostCrt_Fread);
inline constexpr std::uintptr_t kLongjmp = 0x00621fc0;
inline S3RE_CODE_CONSTANT std::uintptr_t kSetjmp3 = S3RE_CODE(0x00621d18, Crt_setjmp3);

// libpng 1.0.2.
inline constexpr std::uintptr_t kPngError = 0x005a9e20;
inline constexpr std::uintptr_t kPngWarning = 0x005a9e60;
inline constexpr std::uintptr_t kPngChunkError = 0x005a9ea0;
inline constexpr std::uintptr_t kPngFormatBuffer = 0x005a9ef0;
inline constexpr std::uintptr_t kPngChunkWarning = 0x005a9f80;
inline S3RE_CODE_CONSTANT std::uintptr_t kPngCreateStruct = S3RE_CODE(0x005aa000, png_create_struct);
inline constexpr std::uintptr_t kPngMalloc = 0x005aa060;
inline constexpr std::uintptr_t kPngFree = 0x005aa0a0;
inline constexpr std::uintptr_t kPngDestroyStruct = 0x005aa050;
inline constexpr std::uintptr_t kPngSetErrorFn = 0x005a9fe0;
inline S3RE_CODE_CONSTANT std::uintptr_t kPngSetReadFn = S3RE_CODE(0x005a9af0, png_set_read_fn);
inline S3RE_CODE_CONSTANT std::uintptr_t kPngZalloc = S3RE_CODE(0x005a4e30, png_zalloc);
inline S3RE_CODE_CONSTANT std::uintptr_t kPngZfree = S3RE_CODE(0x005a4ea0, png_zfree);
inline constexpr std::uintptr_t kPngReadData = 0x005a9ac0;
inline constexpr std::uintptr_t kPngCalculateCrc = 0x005a4ee0;
inline S3RE_CODE_CONSTANT std::uintptr_t kPngDefaultReadData = S3RE_CODE(0x005a9b50, png_default_read_data);

// zlib 1.1.3.
inline constexpr std::uintptr_t kCrc32 = 0x005aa130;
inline constexpr std::uintptr_t kInflateInit = 0x005aa480;  // inflateInit_

using MallocFn = void*(__cdecl*)(std::size_t size);
using CallocFn = void*(__cdecl*)(std::size_t count, std::size_t size);
using FreadFn = std::size_t(__cdecl*)(void* buffer, std::size_t size, std::size_t count, void* file);
using LongjmpFn = void(__cdecl*)(void* jmpbuf, int value);
using PngMessageFn = void(__cdecl*)(PngStruct* png, const char* message);
using PngFormatBufferFn = void(__cdecl*)(PngStruct* png, char* buffer, const char* message);
using PngCreateStructFn = void*(__cdecl*)(std::int32_t type);
using PngMallocFn = void*(__cdecl*)(PngStruct* png, std::uint32_t size);
using PngFreeFn = void(__cdecl*)(PngStruct* png, void* block);
using PngDataFn = void(__cdecl*)(PngStruct* png, std::uint8_t* data, std::uint32_t length);
using Crc32Fn = std::uint32_t(__cdecl*)(std::uint32_t crc, const std::uint8_t* buffer, std::uint32_t length);

#if S3RE_WITH_TESTS
template <typename Fn>
Fn At(std::uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}
#endif  // S3RE_WITH_TESTS

}  // namespace calls
}  // namespace s3re::thirdparty

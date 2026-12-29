// libpng 1.0.2's memory functions (pngmem.c, png.c), statically linked into
// S3.EXE for PaintLib's PNG decoder (re/picture_code.md). All cdecl; the
// memory comes from the C runtime's malloc/free (0x621784 / 0x621b7e).
//
// png_create_struct (0x005aa000): (type): a zeroed png_struct (type 1,
//   0x20c bytes) or png_info (type 2, 0xb8 bytes); null for other types or
//   when malloc fails.
// png_destroy_struct (0x005aa050): (ptr): free(ptr) unless null.
// png_malloc (0x005aa060): (png_ptr, size): null for a null png_ptr or size
//   0; otherwise malloc(size), png_error("Out of Memory") when that fails.
// png_memcpy_check (0x005aa0c0): (png_ptr, dst, src, size): memcpy, returns
//   dst (the 16-bit size check is compiled out).
// png_memset_check (0x005aa0f0): (png_ptr, dst, value, size): memset,
//   returns dst.
// png_zalloc (0x005a4e30): zlib's allocator for libpng: (png_ptr, items,
//   size): png_malloc(items * size), zeroed (in two parts above 32 KB, as
//   the 16-bit-safe original does).
// png_zfree (0x005a4ea0): (png_ptr, ptr): png_free.
// png_create_info_struct (0x005a4f30): (png_ptr): null for a null png_ptr,
//   else png_create_struct(2), zeroed again (png_info_init inlined).

#include "game/texts.h"
#include "hooks.h"
#include "thirdparty/inlined_memcpy.h"
#include "thirdparty/png_calls.h"
#include "thirdparty/png_struct.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::thirdparty {

namespace {

constexpr std::uint32_t kPngStructBytes = sizeof(PngStruct);
constexpr std::uint32_t kPngInfoBytes = sizeof(PngInfo);
constexpr std::uint32_t kZallocChunk = 0x8000;  // png_zalloc clears 32 KB at a time

}  // namespace

void* __cdecl png_create_struct(std::int32_t type);
void __cdecl png_destroy_struct(void* block);
void* __cdecl png_malloc(PngStruct* png, std::uint32_t size);
void* __cdecl png_memcpy_check(PngStruct* png, void* dst, const void* src, std::uint32_t size);
void* __cdecl png_memset_check(PngStruct* png, void* dst, std::int32_t value, std::uint32_t size);
void* __cdecl png_zalloc(void* png, std::uint32_t items, std::uint32_t size);
void __cdecl png_zfree(void* png, void* block);
PngInfo* __cdecl png_create_info_struct(PngStruct* png);

using CreateStructFn = decltype(&png_create_struct);
S3RE_HOOK(0x005aa000, png_create_struct, CreateStructFn, Original_png_create_struct, png_create_struct);
using DestroyStructFn = decltype(&png_destroy_struct);
S3RE_HOOK(0x005aa050, png_destroy_struct, DestroyStructFn, Original_png_destroy_struct, png_destroy_struct);
using PngMallocFn = decltype(&png_malloc);
S3RE_HOOK(0x005aa060, png_malloc, PngMallocFn, Original_png_malloc, png_malloc);
using MemcpyCheckFn = decltype(&png_memcpy_check);
S3RE_HOOK(0x005aa0c0, png_memcpy_check, MemcpyCheckFn, Original_png_memcpy_check, png_memcpy_check);
using MemsetCheckFn = decltype(&png_memset_check);
S3RE_HOOK(0x005aa0f0, png_memset_check, MemsetCheckFn, Original_png_memset_check, png_memset_check);
using ZallocFn = decltype(&png_zalloc);
S3RE_HOOK(0x005a4e30, png_zalloc, ZallocFn, Original_png_zalloc, png_zalloc);
using ZfreeFn = decltype(&png_zfree);
S3RE_HOOK(0x005a4ea0, png_zfree, ZfreeFn, Original_png_zfree, png_zfree);
using CreateInfoFn = decltype(&png_create_info_struct);
S3RE_HOOK(0x005a4f30, png_create_info_struct, CreateInfoFn, Original_png_create_info_struct, png_create_info_struct);

// Purpose: Allocates libpng's main or info structure, zeroed.
void* __cdecl png_create_struct(std::int32_t type) {
    std::uint32_t size = 0;
    if (type == kPngStructInfo) {
        size = kPngInfoBytes;
    } else if (type == kPngStructPng) {
        size = kPngStructBytes;
    } else {
        return nullptr;
    }
    void* const block = S3RE_CALL(calls::kMalloc, msvc6::Crt_Malloc)(size);
    if (block != nullptr) {
        std::memset(block, 0, size);
    }
    return block;
}

// Purpose: Frees a structure made by png_create_struct.
void __cdecl png_destroy_struct(void* block) {
    if (block != nullptr) {
        S3RE_CALL(calls::kFree, msvc6::HostCrt_Free)(block);
    }
}

// Purpose: libpng's allocator; running out of memory is a fatal PNG error.
void* __cdecl png_malloc(PngStruct* png, std::uint32_t size) {
    if (png == nullptr || size == 0) {
        return nullptr;
    }
    void* const block = S3RE_CALL(calls::kMalloc, msvc6::Crt_Malloc)(size);
    if (block == nullptr) {
        S3RE_CALL(calls::kPngError, png_error)(png, game::texts::kPngOutOfMemory);
    }
    return block;
}

// Purpose: libpng's memcpy (copies decoded rows).
void* __cdecl png_memcpy_check(PngStruct* /*png*/, void* dst, const void* src, std::uint32_t size) {
    CopyBytes(dst, src, size);
    return dst;
}

// Purpose: libpng's memset (clears row buffers).
void* __cdecl png_memset_check(PngStruct* /*png*/, void* dst, std::int32_t value, std::uint32_t size) {
    std::memset(dst, value, size);
    return dst;
}

// Purpose: The allocator libpng hands to zlib: zeroed memory from png_malloc.
// (zlib's alloc_func: the opaque pointer is the PngStruct.)
void* __cdecl png_zalloc(void* opaque, std::uint32_t items, std::uint32_t size) {
    auto* const png = static_cast<PngStruct*>(opaque);
    const std::uint32_t bytes = items * size;
    auto* const block = static_cast<std::uint8_t*>(S3RE_CALL(calls::kPngMalloc, png_malloc)(png, bytes));
    if (bytes > kZallocChunk) {  // two memsets in the original
        std::memset(block, 0, kZallocChunk);
        std::memset(block + kZallocChunk, 0, bytes - kZallocChunk);
    } else {
        std::memset(block, 0, bytes);
    }
    return block;
}

// Purpose: The deallocator libpng hands to zlib.
void __cdecl png_zfree(void* opaque, void* block) {
    S3RE_CALL(calls::kPngFree, game::png_free)(static_cast<PngStruct*>(opaque), block);
}

// Purpose: Allocates the info structure that receives a PNG's header data.
PngInfo* __cdecl png_create_info_struct(PngStruct* png) {
    if (png == nullptr) {
        return nullptr;
    }
    auto* const info = static_cast<PngInfo*>(S3RE_CALL(calls::kPngCreateStruct, png_create_struct)(kPngStructInfo));
    if (info != nullptr) {
        std::memset(info, 0, sizeof(PngInfo));  // png_info_init
    }
    return info;
}

}  // namespace s3re::thirdparty

// zlib 1.1.3's checksums and default allocator (crc32.c, adler32.c, zutil.c),
// statically linked into S3.EXE for libpng (re/picture_code.md). All cdecl.
//
// zlib::crc32 (0x005aa130): crc32(crc, buf, len). 0 for a null buffer;
//   otherwise the table-driven CRC-32 over len bytes (eight per round, then
//   the rest), with the table at 0x65c1c4.
// zlib::adler32 (0x005b13f0): adler32(adler, buf, len). 1 for a null buffer;
//   otherwise both sums are reduced modulo 65521 after every 5552 bytes
//   (NMAX), sixteen bytes per inner round.
// zlib::zcalloc (0x005b1520): zcalloc(opaque, items, size) = calloc(items,
//   size) (the C runtime's calloc 0x622199).
// zlib::zcfree (0x005b1540): zcfree(opaque, ptr) = free(ptr) (0x621b7e).

#include "game/tables.h"
#include "hooks.h"
#include "thirdparty/png_calls.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::thirdparty {

using game::g_zlibCrcTable;

namespace {

constexpr std::uint32_t kAdlerBase = 65521;  // the largest prime below 65536
constexpr std::uint32_t kAdlerNmax = 5552;   // bytes before the sums could overflow

}  // namespace

std::uint32_t __cdecl zlib_crc32(std::uint32_t crc, const std::uint8_t* buffer, std::uint32_t length);
std::uint32_t __cdecl zlib_adler32(std::uint32_t adler, const std::uint8_t* buffer, std::uint32_t length);
void* __cdecl zlib_zcalloc(void* opaque, std::uint32_t items, std::uint32_t size);
void __cdecl zlib_zcfree(void* opaque, void* block);

using Crc32Fn = decltype(&zlib_crc32);
S3RE_HOOK(0x005aa130, zlib_crc32, Crc32Fn, Original_zlib_crc32, zlib_crc32);
using Adler32Fn = decltype(&zlib_adler32);
S3RE_HOOK(0x005b13f0, zlib_adler32, Adler32Fn, Original_zlib_adler32, zlib_adler32);
using ZcallocFn = decltype(&zlib_zcalloc);
S3RE_HOOK(0x005b1520, zlib_zcalloc, ZcallocFn, Original_zlib_zcalloc, zlib_zcalloc);
using ZcfreeFn = decltype(&zlib_zcfree);
S3RE_HOOK(0x005b1540, zlib_zcfree, ZcfreeFn, Original_zlib_zcfree, zlib_zcfree);

// Purpose: The CRC-32 of a block of bytes, continuing a running value
// (libpng checks every PNG chunk with it).
std::uint32_t __cdecl zlib_crc32(std::uint32_t crc, const std::uint8_t* buffer, std::uint32_t length) {
    if (buffer == nullptr) {
        return 0;
    }
    crc = ~crc;
    for (; length > 0; --length) {  // the original unrolls eight bytes per round
        crc = g_zlibCrcTable[(crc ^ *buffer++) & 0xff] ^ (crc >> 8);
    }
    return ~crc;
}

// Purpose: The Adler-32 checksum of a block of bytes, continuing a running
// value (zlib checks the inflated data of a PNG image with it).
std::uint32_t __cdecl zlib_adler32(std::uint32_t adler, const std::uint8_t* buffer, std::uint32_t length) {
    std::uint32_t low = adler & 0xffff;
    std::uint32_t high = adler >> 16;
    if (buffer == nullptr) {
        return 1;
    }
    while (length > 0) {
        const std::uint32_t chunk = length < kAdlerNmax ? length : kAdlerNmax;
        length -= chunk;
        for (std::uint32_t i = 0; i < chunk; ++i) {  // sixteen per round in the original
            low += *buffer++;
            high += low;
        }
        low %= kAdlerBase;
        high %= kAdlerBase;
    }
    return (high << 16) | low;
}

// Purpose: zlib's default allocator (zeroed memory from the C runtime).
void* __cdecl zlib_zcalloc(void* /*opaque*/, std::uint32_t items, std::uint32_t size) {
    return S3RE_CALL(calls::kCalloc, msvc6::HostCrt_Calloc)(items, size);
}

// Purpose: zlib's default deallocator.
void __cdecl zlib_zcfree(void* /*opaque*/, void* block) {
    S3RE_CALL(calls::kFree, msvc6::HostCrt_Free)(block);
}

}  // namespace s3re::thirdparty

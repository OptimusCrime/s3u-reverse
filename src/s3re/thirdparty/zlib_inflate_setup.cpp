// zlib 1.1.3's inflate setup and teardown (inflate.c, infblock.c,
// infcodes.c, inftrees.c), statically linked into S3.EXE for libpng
// (re/picture_code.md). All cdecl; memory goes through the stream's zalloc /
// zfree (+0x20 / +0x24, opaque +0x28), the checksum through the blocks
// state's check function.
//
// zlib::inflate_trees_fixed (0x005b2a70): (bl, bd, tl, td, z): the fixed
//   Huffman tables of inffixed.h (9 / 5 bits, tables at 0x7348e8 / 0x7358e8);
//   Z_OK.
// zlib::inflate_codes_new (0x005b1b50): (bl, bd, tl, td, z): a 0x1c-byte
//   codes state (mode START, the two bit counts as bytes, the two trees), or
//   null.
// zlib::inflate_codes_free (0x005b2340): (c, z): ZFREE.
// zlib::inflate_blocks_reset (0x005b0520): (s, z, c): *c = check if c; frees
//   the bit-length table (modes BTREE / DTREE) or the codes state (CODES);
//   mode TYPE, no bits, read = write = window; with a check function,
//   check = z->adler = check(0, null, 0).
// zlib::inflate_blocks_new (0x005b05a0): (z, check, window size): the 0x40-
//   byte state, 1440 huft entries of 8 bytes and the window (freed again if a
//   later allocation fails); reset inlined.
// zlib::inflate_blocks_free (0x005b1360): reset inlined, then frees window,
//   hufts and the state; Z_OK.
// zlib::inflateReset (0x005aa270): Z_STREAM_ERROR without a stream or state;
//   totals and msg cleared, mode BLOCKS (no zlib header) or METHOD, blocks
//   reset.
// zlib::inflateEnd (0x005aa2c0): Z_STREAM_ERROR without stream, state or
//   zfree; frees the blocks and the state.
// zlib::inflateInit2_ (0x005aa310): (z, windowBits, version, stream_size):
//   Z_VERSION_ERROR unless the version's first character is '1' and the
//   size 0x38; default allocator (zcalloc / zcfree); negative windowBits:
//   no zlib header; outside 8..15: inflateEnd and Z_STREAM_ERROR; the blocks
//   state with adler32 (none without a header); Z_MEM_ERROR when memory runs
//   out; inflateEnd and inflateReset inlined.
// zlib::inflateInit_ (0x005aa480): inflateInit2_ with 15 window bits.

#include "game/call.h"
#include "game/tables.h"
#include "game/texts.h"
#include "hooks.h"
#include "thirdparty/png_calls.h"
#include "thirdparty/png_struct.h"
#include "thirdparty/zlib_state.h"

#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace s3re::thirdparty {

// zlib's default allocator and adler32 (thirdparty/zlib_checksums.cpp).
void* __cdecl zlib_zcalloc(void* opaque, std::uint32_t items, std::uint32_t size);
void __cdecl zlib_zcfree(void* opaque, void* block);
std::uint32_t __cdecl zlib_adler32(std::uint32_t adler, const std::uint8_t* buffer, std::uint32_t length);

namespace {

constexpr std::uint32_t kHuftBytes = sizeof(InflateHuft);
constexpr std::int32_t kDefaultWindowBits = 15;
constexpr std::int32_t kMinWindowBits = 8;
constexpr std::int32_t kMaxWindowBits = 15;
constexpr std::uint32_t kStreamSize = sizeof(ZStream);

S3RE_CODE_CONSTANT std::uintptr_t kZcalloc = S3RE_CODE(0x005b1520, zlib_zcalloc);
S3RE_CODE_CONSTANT std::uintptr_t kZcfree = S3RE_CODE(0x005b1540, zlib_zcfree);
S3RE_CODE_CONSTANT std::uintptr_t kAdler32 = S3RE_CODE(0x005b13f0, zlib_adler32);
constexpr std::uintptr_t kInflateCodesFree = 0x005b2340;
constexpr std::uintptr_t kInflateBlocksReset = 0x005b0520;
constexpr std::uintptr_t kInflateBlocksNew = 0x005b05a0;
constexpr std::uintptr_t kInflateBlocksFree = 0x005b1360;
constexpr std::uintptr_t kInflateInit2 = 0x005aa310;

void* Allocate(ZStream* z, std::uint32_t items, std::uint32_t size) {
    return z->zalloc(z->opaque, items, size);
}

void Release(ZStream* z, void* block) {
    z->zfree(z->opaque, block);
}

// The end of inflate_blocks_reset (also inlined into blocks_new and
// blocks_free): no bits, empty window, a fresh check value.
void ResetWindow(InflateBlocks* s, ZStream* z) {
    s->mode = kBlocksType;
    s->bitk = 0;
    s->bitb = 0;
    s->read = s->write = s->window;
    if (s->checkfn != nullptr) {
        z->adler = s->check = s->checkfn(0, nullptr, 0);
    }
}

// inflate_blocks_reset without the *c store (inlined into blocks_free).
void FreeModeData(InflateBlocks* s, ZStream* z) {
    if (s->mode == kBlocksBtree || s->mode == kBlocksDtree) {
        Release(z, s->blens);
    }
    if (s->mode == kBlocksCodes) {
        S3RE_CALL(kInflateCodesFree, zlib_inflate_codes_free)(s->codes, z);
    }
}

// inflateEnd's body (inlined into inflateInit2_).
std::int32_t EndStream(ZStream* z) {
    if (z == nullptr || z->state == nullptr || z->zfree == nullptr) {
        return kZStreamError;
    }
    InflateState* state = z->state;
    if (state->blocks != nullptr) {
        S3RE_CALL(kInflateBlocksFree, zlib_inflate_blocks_free)(state->blocks, z);
    }
    Release(z, z->state);
    z->state = nullptr;
    return kZOk;
}

// inflateReset's body (inlined into inflateInit2_).
std::int32_t ResetStream(ZStream* z) {
    if (z == nullptr || z->state == nullptr) {
        return kZStreamError;
    }
    z->total_in = z->total_out = 0;
    z->msg = nullptr;
    InflateState* state = z->state;
    state->mode = state->nowrap != 0 ? kInflateBlocks : kInflateMethod;
    S3RE_CALL(kInflateBlocksReset, zlib_inflate_blocks_reset)(state->blocks, z, nullptr);
    return kZOk;
}

}  // namespace

using StreamFn = std::int32_t(__cdecl*)(ZStream* z);

std::int32_t __cdecl zlib_inflate_trees_fixed(std::uint32_t* bl, std::uint32_t* bd, const void** tl, const void** td,
                                              ZStream* z);
InflateCodes* __cdecl zlib_inflate_codes_new(std::uint32_t bl, std::uint32_t bd, const InflateHuft* tl, const InflateHuft* td,
                                             ZStream* z);
void __cdecl zlib_inflate_codes_free(void* codes, ZStream* z);
void __cdecl zlib_inflate_blocks_reset(InflateBlocks* s, ZStream* z, std::uint32_t* check);
InflateBlocks* __cdecl zlib_inflate_blocks_new(ZStream* z, ZCheckFunc check, std::uint32_t windowSize);
std::int32_t __cdecl zlib_inflate_blocks_free(InflateBlocks* s, ZStream* z);
std::int32_t __cdecl zlib_inflateReset(ZStream* z);
std::int32_t __cdecl zlib_inflateEnd(ZStream* z);
std::int32_t __cdecl zlib_inflateInit2_(ZStream* z, std::int32_t windowBits, const char* version,
                                        std::int32_t streamSize);
std::int32_t __cdecl zlib_inflateInit_(ZStream* z, const char* version, std::int32_t streamSize);

using TreesFixedFn = decltype(&zlib_inflate_trees_fixed);
S3RE_HOOK(0x005b2a70, zlib_inflate_trees_fixed, TreesFixedFn, Original_zlib_inflate_trees_fixed,
          zlib_inflate_trees_fixed);
using CodesNewFn = decltype(&zlib_inflate_codes_new);
S3RE_HOOK(0x005b1b50, zlib_inflate_codes_new, CodesNewFn, Original_zlib_inflate_codes_new, zlib_inflate_codes_new);
using CodesFreeFn = decltype(&zlib_inflate_codes_free);
S3RE_HOOK(0x005b2340, zlib_inflate_codes_free, CodesFreeFn, Original_zlib_inflate_codes_free, zlib_inflate_codes_free);
using BlocksResetFn = decltype(&zlib_inflate_blocks_reset);
S3RE_HOOK(0x005b0520, zlib_inflate_blocks_reset, BlocksResetFn, Original_zlib_inflate_blocks_reset,
          zlib_inflate_blocks_reset);
using BlocksNewFn = decltype(&zlib_inflate_blocks_new);
S3RE_HOOK(0x005b05a0, zlib_inflate_blocks_new, BlocksNewFn, Original_zlib_inflate_blocks_new, zlib_inflate_blocks_new);
using BlocksFreeFn = decltype(&zlib_inflate_blocks_free);
S3RE_HOOK(0x005b1360, zlib_inflate_blocks_free, BlocksFreeFn, Original_zlib_inflate_blocks_free,
          zlib_inflate_blocks_free);
S3RE_HOOK(0x005aa270, zlib_inflateReset, decltype(&zlib_inflateReset), Original_zlib_inflateReset, zlib_inflateReset);
S3RE_HOOK(0x005aa2c0, zlib_inflateEnd, decltype(&zlib_inflateEnd), Original_zlib_inflateEnd, zlib_inflateEnd);
using Init2Fn = decltype(&zlib_inflateInit2_);
S3RE_HOOK(0x005aa310, zlib_inflateInit2_, Init2Fn, Original_zlib_inflateInit2_, zlib_inflateInit2_);
using InitFn = decltype(&zlib_inflateInit_);
S3RE_HOOK(0x005aa480, zlib_inflateInit_, InitFn, Original_zlib_inflateInit_, zlib_inflateInit_);

// Purpose: The fixed Huffman tables of a "fixed codes" deflate block.
std::int32_t __cdecl zlib_inflate_trees_fixed(std::uint32_t* bl, std::uint32_t* bd, const void** tl, const void** td,
                                              ZStream* /*z*/) {
    *bl = game::g_zlibFixedBl;
    *bd = game::g_zlibFixedBd;
    *tl = &game::g_zlibFixedTl;
    *td = &game::g_zlibFixedTd;
    return kZOk;
}

// Purpose: Allocates the decoder state of one compressed block.
InflateCodes* __cdecl zlib_inflate_codes_new(std::uint32_t bl, std::uint32_t bd, const InflateHuft* tl, const InflateHuft* td,
                                             ZStream* z) {
    auto* c = static_cast<InflateCodes*>(Allocate(z, 1, sizeof(InflateCodes)));
    if (c != nullptr) {
        c->mode = 0;  // START
        c->lbits = static_cast<std::uint8_t>(bl);
        c->dbits = static_cast<std::uint8_t>(bd);
        c->ltree = tl;
        c->dtree = td;
    }
    return c;
}

// Purpose: Frees a block's decoder state.
void __cdecl zlib_inflate_codes_free(void* codes, ZStream* z) {
    Release(z, codes);
}

// Purpose: Resets the block decoder (between streams or on errors).
void __cdecl zlib_inflate_blocks_reset(InflateBlocks* s, ZStream* z, std::uint32_t* check) {
    if (check != nullptr) {
        *check = s->check;
    }
    FreeModeData(s, z);
    ResetWindow(s, z);
}

// Purpose: Allocates the block decoder with its Huffman table space and
// sliding window.
InflateBlocks* __cdecl zlib_inflate_blocks_new(ZStream* z, ZCheckFunc check, std::uint32_t windowSize) {
    auto* s = static_cast<InflateBlocks*>(Allocate(z, 1, sizeof(InflateBlocks)));
    if (s == nullptr) {
        return nullptr;
    }
    s->hufts = static_cast<InflateHuft*>(Allocate(z, kHuftBytes, kHuftEntries));
    if (s->hufts == nullptr) {
        Release(z, s);
        return nullptr;
    }
    s->window = static_cast<std::uint8_t*>(Allocate(z, 1, windowSize));
    if (s->window == nullptr) {
        Release(z, s->hufts);
        Release(z, s);
        return nullptr;
    }
    s->end = s->window + windowSize;
    s->checkfn = check;
    ResetWindow(s, z);  // inflate_blocks_reset(s, z, Z_NULL), mode TYPE
    return s;
}

// Purpose: Frees the block decoder.
std::int32_t __cdecl zlib_inflate_blocks_free(InflateBlocks* s, ZStream* z) {
    FreeModeData(s, z);
    ResetWindow(s, z);
    Release(z, s->window);
    Release(z, s->hufts);
    Release(z, s);
    return kZOk;
}

// Purpose: Restarts an inflate stream.
std::int32_t __cdecl zlib_inflateReset(ZStream* z) {
    return ResetStream(z);
}

// Purpose: Frees an inflate stream's state.
std::int32_t __cdecl zlib_inflateEnd(ZStream* z) {
    return EndStream(z);
}

// Purpose: Sets up an inflate stream (libpng: one per PNG's image data).
std::int32_t __cdecl zlib_inflateInit2_(ZStream* z, std::int32_t windowBits, const char* version,
                                        std::int32_t streamSize) {
    if (version == nullptr || version[0] != game::texts::kZlibVersion.c_str()[0] ||
        streamSize != static_cast<std::int32_t>(kStreamSize)) {
        return kZVersionError;
    }
    if (z == nullptr) {
        return kZStreamError;
    }
    z->msg = nullptr;
    if (z->zalloc == nullptr) {
        z->zalloc = S3RE_CALL(kZcalloc, zlib_zcalloc);
        z->opaque = nullptr;
    }
    if (z->zfree == nullptr) {
        z->zfree = S3RE_CALL(kZcfree, zlib_zcfree);
    }
    z->state = static_cast<InflateState*>(Allocate(z, 1, sizeof(InflateState)));
    if (z->state == nullptr) {
        return kZMemError;
    }
    InflateState* state = z->state;
    state->blocks = nullptr;
    state->nowrap = 0;
    if (windowBits < 0) {
        windowBits = -windowBits;
        state->nowrap = 1;
    }
    if (windowBits < kMinWindowBits || windowBits > kMaxWindowBits) {
        EndStream(z);
        return kZStreamError;
    }
    state->wbits = static_cast<std::uint32_t>(windowBits);
    const ZCheckFunc check = state->nowrap != 0 ? nullptr : S3RE_CALL(kAdler32, zlib_adler32);
    state->blocks = S3RE_CALL(kInflateBlocksNew, zlib_inflate_blocks_new)(z, check, 1u << windowBits);
    if (z->state->blocks == nullptr) {
        EndStream(z);
        return kZMemError;
    }
    ResetStream(z);
    return kZOk;
}

// Purpose: inflateInit with the default 32 KB window.
std::int32_t __cdecl zlib_inflateInit_(ZStream* z, const char* version, std::int32_t streamSize) {
    return S3RE_CALL(kInflateInit2, zlib_inflateInit2_)(z, kDefaultWindowBits, version, streamSize);
}

}  // namespace s3re::thirdparty

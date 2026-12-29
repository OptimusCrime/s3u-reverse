// Host versions (S3RE_HOST_CRT, docs/standalone_plan.md "The host's C
// runtime") of the MSVC 6.0 C runtime's heap, on today's C runtime heap.
// The blocks never meet the original heap in the host: everything that
// allocates or frees through these entry points (our verified operator
// new / delete / malloc, libpng, zlib, the credits, the per-thread
// buffers) gets its blocks here.
//
//   0x00621796 __nh_malloc(size, newMode): null for size > 0xffffffe0;
//              otherwise _heap_alloc 0x6217c2 (the small-block heap or
//              HeapAlloc of the size rounded up to 16, at least 1); on
//              failure with newMode set, _callnewh 0x62847b calls the new
//              handler (_pnhHeap 0x7e95d0; the game never sets one) and
//              tries again while it returns non-zero. cdecl.
//   0x00621b7e free(block): nothing for null (EAX as the caller had it,
//              which operator delete passes on); otherwise the block goes
//              back to its heap. cdecl.
//   0x00622199 calloc(count, size): count * size in 32 bits (overflow
//              wraps, as the original's imul), null above 0xffffffe0,
//              zero-filled; the new handler as above when _newmode
//              0x7e95cc is set. cdecl.
//
// The blocks are the C++ library's, always zero-filled: the game reads some
// fields it never writes (the lobby dialog's private chat slot flags +0x5e7c
// and move mask +0x5e34, game/ui/lobby_dialog_layout.h), which are zero in the
// original's fresh heap; a block with other code's text in it changed what the game did
// (2026-12-19). The original's size rules apply (0 -> 1 byte); the addresses
// and the 8- vs 16-byte rounding are the library's own (the original's
// small-block heap for blocks up to 1016 bytes is not reproduced).

#include "common/word_size.h"
#include "game/globals.h"
#include "host/host_mode.h"
#include "host/guard_heap.h"
#include "msvc6/host_crt.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace s3re::msvc6 {

namespace {

using game::g_crtNewHandler;
using game::g_crtNewMode;

constexpr std::uint32_t kLargestRequest = 0xffffffe0u;  // _HEAP_MAXREQ
constexpr std::uint32_t kParagraph = 16;

// _callnewh 0x62847b: the new handler's verdict (true: try again).
bool CallNewHandler(std::uint32_t size) {
    const game::CrtNewHandler handler = g_crtNewHandler;
    return handler != nullptr && handler(size) != 0;
}

// _heap_alloc 0x6217c2: at least one byte, zero-filled. Null above 2 GB: a 32-bit
// program has no such block, and the Debug library reports the request in a window.
void* HeapAllocate(std::uint32_t size) {
    constexpr std::uint32_t kLargestBlock = 0x7fffffff;
    if (size > kLargestBlock) {
        return nullptr;
    }
    if (void* const block = host::GuardedBlock(size)) {
        return block;
    }
    return std::calloc(1, size == 0 ? 1 : size);
}

}  // namespace

// Purpose: The C runtime's allocator under malloc and operator new: a heap
// block, null when the heap is full (after asking the new handler, if the
// mode says so).
void* __cdecl HostCrt_NhMalloc(std::uint32_t size, std::int32_t newMode) {
    if (size > kLargestRequest) {
        return nullptr;
    }
    for (;;) {
        void* block = HeapAllocate(size);
        if (block != nullptr || newMode == 0) {
            return block;
        }
        if (!CallNewHandler(size)) {
            return nullptr;
        }
    }
}

// free's work for a real block.
void __cdecl HostCrt_FreeBlock(void* block) {
    if (!host::ReleaseGuardedBlock(block)) {
        std::free(block);
    }
}

// Purpose: The C runtime's free: gives a block back to the heap; a null
// block returns at once with EAX unchanged (operator delete hands that
// EAX to its callers), so this is a naked thunk.
void __cdecl HostCrt_Free(void* block) {
    if (block != nullptr) {
        HostCrt_FreeBlock(block);
    }
}

// Purpose: The C runtime's calloc: a zero-filled block of count * size
// bytes (the product wraps at 32 bits as in the original); used by libpng,
// zlib and the per-thread data.
void* __cdecl HostCrt_Calloc(std::uint32_t count, std::uint32_t size) {
    const std::uint32_t total = count * size;
    std::uint32_t request = total;  // what the new handler is told
    if (request <= kLargestRequest) {
        request = ((request == 0 ? 1 : request) + kParagraph - 1) & ~(kParagraph - 1);
    }
    for (;;) {
        if (request <= kLargestRequest) {
            if (void* block = HeapAllocate(total)) {
                return block;
            }
        }
        if (g_crtNewMode == 0 || !CallNewHandler(request)) {
            return nullptr;
        }
    }
}

S3RE_HOST_CRT(0x00621796, __nh_malloc, HostCrt_NhMalloc);
S3RE_HOST_CRT(0x00621b7e, free, HostCrt_Free);
S3RE_HOST_CRT(0x00622199, calloc, HostCrt_Calloc);

namespace host_crt {

void* Allocate(std::uint32_t size) {
    return HostCrt_NhMalloc(size, g_crtNewMode);
}

void* AllocateZeroed(std::uint32_t count, std::uint32_t size) {
    return HostCrt_Calloc(count, size);
}

void Release(void* block) {
    if (block != nullptr) {
        HostCrt_FreeBlock(block);
    }
}

}  // namespace host_crt

}  // namespace s3re::msvc6

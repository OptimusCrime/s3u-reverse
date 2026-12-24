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
// The blocks come from a heap of their own, as the original's: _heap_init
// 0x628496 makes _crtheap 0x7e9740 with HeapCreate(0, 0x1000, 0) (flags 0
// for the multithreaded runtime) and _heap_alloc takes its large blocks
// from it with HeapAlloc. Not the process heap: our DLL, the logging,
// DirectX and Winsock allocate there, so a game block could get memory they
// freed. The game reads some fields it never writes (the lobby dialog's
// private chat slot flags +0x5e7c and move mask +0x5e34,
// game/ui/lobby_dialog_layout.h),
// which are zero in the original's fresh heap; on the shared process heap
// they held other code's text after unrelated changes (2026-12-19). Not
// the Debug C runtime's malloc either, which reports requests near 4 GB in
// a dialog. The original's size rules apply (0 -> 1 byte); the addresses
// and the 8- vs 16-byte rounding are the heap's own (the original's
// small-block heap for blocks up to 1016 bytes is not reproduced).

#include "game/globals.h"
#include "host/host_mode.h"
#include "msvc6/host_crt.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstdint>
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

// _crtheap 0x7e9740: the C runtime's heap, made on first use as _heap_init
// 0x628496 makes it (HeapCreate(0, 0x1000, 0)); a thread that loses the
// race to make it gives its own back.
HANDLE CrtHeap() {
    static HANDLE s_heap = nullptr;
    HANDLE heap = static_cast<HANDLE>(InterlockedCompareExchangePointer(&s_heap, nullptr, nullptr));
    if (heap == nullptr) {
        HANDLE const made = HeapCreate(0, 0x1000, 0);
        heap = static_cast<HANDLE>(InterlockedCompareExchangePointer(&s_heap, made, nullptr));
        if (heap == nullptr) {
            heap = made;
        } else {
            HeapDestroy(made);
        }
    }
    return heap;
}

#ifdef _WIN64
// S3RE_GUARD_HEAP=1, to find overruns and uses after free in the 64-bit build
// (a size that was right for 32-bit pointers only): every block ends at a page
// nobody may touch, and a freed block's pages are never used again, so the
// faulting instruction is the bug. One gigabyte of addresses; when they are
// used up, the ordinary heap again.
class GuardHeap {
public:
    GuardHeap() {
        char value[4] = {};
        if (GetEnvironmentVariableA("S3RE_GUARD_HEAP", value, sizeof(value)) == 1 && value[0] == '1') {
            base_ = static_cast<std::uint8_t*>(VirtualAlloc(nullptr, kBytes, MEM_RESERVE, PAGE_NOACCESS));
        }
    }
    void* Allocate(std::uint32_t size) {
        if (base_ == nullptr) return nullptr;
        const std::uint32_t used = (size + kAlignment - 1) & ~(kAlignment - 1);
        const LONG64 pages = (used + kPage - 1) / kPage;
        const LONG64 first = InterlockedExchangeAdd64(&next_, (pages + 1) * kPage);
        if (first + (pages + 1) * kPage > kBytes) return nullptr;
        if (VirtualAlloc(base_ + first, pages * kPage, MEM_COMMIT, PAGE_READWRITE) == nullptr) return nullptr;
        std::uint8_t* const block = base_ + first + pages * kPage - used;
        std::memset(block, kFresh, used);
        return block;
    }
    bool Release(void* block) {
        auto* const byte = static_cast<std::uint8_t*>(block);
        if (base_ == nullptr || byte < base_ || byte >= base_ + kBytes) return false;
        MEMORY_BASIC_INFORMATION region;
        VirtualQuery(byte, &region, sizeof(region));
        if (region.State != MEM_COMMIT) DebugBreak();  // freed twice
        VirtualFree(region.BaseAddress, region.RegionSize, MEM_DECOMMIT);
        return true;
    }

private:
    static constexpr LONG64 kBytes = 1024 * 1024 * 1024;
    static constexpr std::uint32_t kPage = 4096;
    static constexpr std::uint32_t kAlignment = 8;
    static constexpr int kFresh = 0xcd;
    std::uint8_t* base_ = nullptr;
    LONG64 next_ = 0;
};

GuardHeap& Guarded() {
    static GuardHeap s_guarded;
    return s_guarded;
}
#endif

// _heap_alloc 0x6217c2 on the C runtime's heap: at least one byte.
void* HeapAllocate(std::uint32_t size, DWORD flags) {
#ifdef _WIN64
    if (void* const block = Guarded().Allocate(size == 0 ? 1 : size)) {
        if ((flags & HEAP_ZERO_MEMORY) != 0) std::memset(block, 0, size);
        return block;
    }
    // The game reads some fields it never writes (above), which are zero in the
    // original's fresh heap. Here the blocks have other sizes and places, so
    // that is no longer likely by itself.
    flags |= HEAP_ZERO_MEMORY;
#endif
    return HeapAlloc(CrtHeap(), flags, size == 0 ? 1 : size);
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
        void* block = HeapAllocate(size, 0);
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
#ifdef _WIN64
    if (Guarded().Release(block)) return;
#endif
    HeapFree(CrtHeap(), 0, block);
}

// Purpose: The C runtime's free: gives a block back to the heap; a null
// block returns at once with EAX unchanged (operator delete hands that
// EAX to its callers), so this is a naked thunk.
#ifdef _WIN64
void __cdecl HostCrt_Free(void* block) {
    if (block != nullptr) {
        HostCrt_FreeBlock(block);
    }
}
#else
__declspec(naked) void __cdecl HostCrt_Free(void* /*block*/) {
    __asm {
        cmp dword ptr [esp + 4], 0
        je done
        push dword ptr [esp + 4]
        call HostCrt_FreeBlock
        add esp, 4
    done:
        ret
    }
}
#endif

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
            if (void* block = HeapAllocate(total, HEAP_ZERO_MEMORY)) {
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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (in the injected build, where the original heap runs at its
// address): the same requests to the original and to the host version.
// The block addresses are each heap's own, so the observable behaviour is
// compared: null or not, a block writable over its whole size, calloc's
// zeros, the wrapped count * size, and free's EAX for a null block. Each
// block goes back to the heap it came from.

namespace {

using NhMallocFn = void*(__cdecl*)(std::uint32_t size, std::int32_t newMode);
using CallocFn = void*(__cdecl*)(std::uint32_t count, std::uint32_t size);
using FreeFn = void(__cdecl*)(void* block);

const auto OriginalNhMalloc = reinterpret_cast<NhMallocFn>(0x00621796);
const auto OriginalCalloc = reinterpret_cast<CallocFn>(0x00622199);
const auto OriginalFree = reinterpret_cast<FreeFn>(0x00621b7e);

struct HeapFunctions {
    NhMallocFn nhMalloc;
    CallocFn calloc;
    FreeFn free;
};

std::uint32_t RandomSize(test::Rng& rng) {
    switch (rng.Below(6)) {
    case 0: return 0;
    case 1: return rng.Below(64);
    case 2: return 1016 + rng.Below(16);
    case 3: return rng.Below(200000);
    case 4: return kLargestRequest - 16 + rng.Below(48);
    default: return rng.Below(4096);
    }
}

// Calls free(block) with EAX = marker before the call; EAX after it.
std::uint32_t FreeWithEax(FreeFn freeFn, void* block, std::uint32_t marker) {
    std::uint32_t result;
    __asm {
        mov ecx, freeFn
        mov edx, block
        mov eax, marker
        push edx
        call ecx
        add esp, 4
        mov result, eax
    }
    return result;
}

// What a request did: null or not, and for calloc whether the block is all zeros.
struct Outcome {
    bool allocated;
    bool zeroed;
};

Outcome Use(void* block, std::uint32_t size, bool checkZeros) {
    Outcome outcome{block != nullptr, true};
    if (block == nullptr) {
        return outcome;
    }
    auto* bytes = static_cast<std::uint8_t*>(block);
    if (checkZeros) {
        for (std::uint32_t k = 0; k < size; ++k) {
            if (bytes[k] != 0) {
                outcome.zeroed = false;
                break;
            }
        }
    }
    std::memset(bytes, 0xA5, size == 0 ? 1 : size);  // writable over the whole size
    return outcome;
}

void CompareHeap(test::Context& ctx, const HeapFunctions& host) {
    test::Rng& rng = ctx.rng();
    for (int i = 0; i < 300; ++i) {
        const std::uint32_t size = RandomSize(rng);
        const std::int32_t mode = static_cast<std::int32_t>(rng.Below(2));
        void* a = OriginalNhMalloc(size, mode);
        void* b = host.nhMalloc(size, mode);
        const Outcome oa = Use(a, size, false);
        const Outcome ob = Use(b, size, false);
        if (!S3RE_EXPECT_EQ(oa.allocated, ob.allocated)) {
            ctx.Fail(__FILE__, __LINE__, "  __nh_malloc(0x%x, %d)", size, mode);
        }
        OriginalFree(a);
        host.free(b);

        // calloc: small products, products that wrap, and too large ones.
        std::uint32_t count = rng.Below(300);
        std::uint32_t each = rng.Below(300);
        switch (rng.Below(4)) {
        case 0: count = 0x10000; each = 0x10000 + rng.Below(4); break;  // wraps to 0..0x30000
        case 1: count = 0x7fffffff; each = 2; break;                     // 0xfffffffe: too large
        case 2: count = 0; break;
        default: break;
        }
        const std::uint32_t total = count * each;
        void* c = OriginalCalloc(count, each);
        void* d = host.calloc(count, each);
        const Outcome oc = Use(c, total, true);
        const Outcome od = Use(d, total, true);
        if (!S3RE_EXPECT_EQ(oc.allocated, od.allocated) || !S3RE_EXPECT_EQ(oc.zeroed, od.zeroed)) {
            ctx.Fail(__FILE__, __LINE__, "  calloc(0x%x, 0x%x)", count, each);
        }
        OriginalFree(c);
        host.free(d);

        const std::uint32_t marker = rng.Next32();
        if (!S3RE_EXPECT_EQ(FreeWithEax(OriginalFree, nullptr, marker), FreeWithEax(host.free, nullptr, marker))) {
            return;
        }
    }
}

// Deliberately wrong: calloc that refuses wrapped products, free that sets EAX.
void* __cdecl WrongCalloc(std::uint32_t count, std::uint32_t size) {
    if (size != 0 && count > 0xffffffffu / size) {
        return nullptr;
    }
    return HostCrt_Calloc(count, size);
}

void __cdecl WrongFree(void* block) {
    HostCrt_FreeBlock(block);
}

}  // namespace

S3RE_TEST(HostCrtHeap_MatchOriginal) {
    CompareHeap(ctx, {&HostCrt_NhMalloc, &HostCrt_Calloc, &HostCrt_Free});
}

S3RE_TEST(HostCrtHeap_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 0x4C0A1001, true);
    CompareHeap(probe, {&HostCrt_NhMalloc, &WrongCalloc, &HostCrt_Free});
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 0x4C0A1002, true);
    CompareHeap(probe2, {&HostCrt_NhMalloc, &HostCrt_Calloc, &WrongFree});
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6

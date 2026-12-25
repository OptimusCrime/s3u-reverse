// The MSVC 6.0 C runtime's allocation entry points (libs-r12). The heap
// itself (_nh_malloc 0x621796 with its small-block heap and HeapAlloc,
// free 0x621b7e, calloc 0x622199) is platform code (re/crt_dependencies.md):
// these wrappers call it at its address, as the original does.
//
//   0x0061efb9 operator new(size): _nh_malloc(size, 1) (the new handler is
//              called when the heap is full); cdecl.
//   0x00621784 malloc(size): _nh_malloc(size, _newmode 0x7e95cc); cdecl.
//   0x0061e4ef operator delete(block): free(block); cdecl. EAX is free's:
//              for a null block free returns at once and leaves EAX as the
//              caller had it, and callers of destructors see that value
//              (msvc6/game_heap.h, GameOperatorDelete). A C++ function
//              can't keep EAX, so this one is a naked thunk
//              (S3RE_HOOK_NAKED).

#include "common/word_size.h"
#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"

#include <cstdint>

namespace s3re::msvc6 {

// Our replacement called here (S3RE_CALL, game/call.h; msvc6/host_crt_heap.cpp,
// the host's _nh_malloc).
void* __cdecl HostCrt_NhMalloc(std::uint32_t size, std::int32_t newMode);
// The host's free (msvc6/host_crt_heap.cpp, a naked function).
void __cdecl HostCrt_Free(void* block);

namespace {

constexpr std::uintptr_t kNhMalloc = 0x00621796;
#if !S3RE_64BIT()
S3RE_CODE_CONSTANT std::uintptr_t kFree = S3RE_CODE(0x00621b7e, HostCrt_Free);

// free's address for the naked thunk (constant-initialized data).
std::uintptr_t g_freeTarget = kFree;
#endif

// The new handler is called when the heap is full (operator new's mode).
constexpr std::int32_t kCallNewHandler = 1;

void* NhMalloc(std::uint32_t size, std::int32_t newMode) {
    return S3RE_CALL(kNhMalloc, HostCrt_NhMalloc)(size, newMode);
}

}  // namespace

using AllocateFn = void*(__cdecl*)(std::uint32_t size);
using DeleteFn = std::uint32_t(__cdecl*)(void* block);

void* __cdecl Crt_OperatorNew(std::uint32_t size);
void* __cdecl Crt_Malloc(std::uint32_t size);
std::uint32_t __cdecl Crt_OperatorDelete(void* block);

S3RE_HOOK(0x0061efb9, Crt_OperatorNew, decltype(&Crt_OperatorNew), Original_Crt_OperatorNew, Crt_OperatorNew);
S3RE_HOOK(0x00621784, Crt_Malloc, decltype(&Crt_Malloc), Original_Crt_Malloc, Crt_Malloc);
S3RE_HOOK_NAKED(0x0061e4ef, Crt_OperatorDelete, decltype(&Crt_OperatorDelete), Original_Crt_OperatorDelete,
                Crt_OperatorDelete);

// Purpose: The game's operator new: a heap block (null only when the new
// handler gives up).
void* __cdecl Crt_OperatorNew(std::uint32_t size) {
    return NhMalloc(size, kCallNewHandler);
}

// Purpose: malloc: a heap block, with the new-handler mode the C runtime
// was set to.
void* __cdecl Crt_Malloc(std::uint32_t size) {
    return NhMalloc(size, game::g_crtNewMode);
}

// Purpose: The game's operator delete: gives the block back to the heap
// (free), EAX as free leaves it.
#if S3RE_64BIT()
// (No 64-bit code reads the left-over EAX: 0.)
std::uint32_t __cdecl Crt_OperatorDelete(void* block) {
    HostCrt_Free(block);
    return 0;
}
#else
__declspec(naked) std::uint32_t __cdecl Crt_OperatorDelete(void* /*block*/) {
    __asm {
        push dword ptr [esp + 4]  // block
        call dword ptr [g_freeTarget]
        pop ecx
        ret
    }
}
#endif

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: random sizes (0, small, the small-block heap's limit, large, above
// 0xffffffe0: null without calling the handler); each block from one
// implementation freed by the other one's delete (both use the same heap);
// delete's EAX for a null block (the caller's EAX) and for a real one. The
// exact _nh_malloc / free arguments are compared by the emulator specs
// (Crt_OperatorNew, Crt_Malloc, Crt_OperatorDelete).

namespace {

std::uint32_t RandomSize(test::Rng& rng) {
    switch (rng.Below(6)) {
    case 0: return 0;
    case 1: return rng.Below(64);
    case 2: return 1016 + rng.Below(16);  // around the small-block heap's 1016-byte threshold
    case 3: return rng.Below(100000);
    case 4: return 0xffffffe0u + rng.Below(32);
    default: return rng.Below(4096);
    }
}

// Calls delete(block) with EAX = marker before the call; EAX after it.
std::uint32_t DeleteWithEax(DeleteFn deleteFn, void* block, std::uint32_t marker) {
    std::uint32_t result;
    __asm {
        mov ecx, deleteFn
        mov edx, block
        mov eax, marker
        push edx
        call ecx
        add esp, 4
        mov result, eax
    }
    return result;
}

void CompareHeap(test::Context& ctx, AllocateFn ourNew, AllocateFn ourMalloc, DeleteFn ourDelete) {
    test::Rng& rng = ctx.rng();
    for (int i = 0; i < 400; ++i) {
        const std::uint32_t size = RandomSize(rng);
        const bool useMalloc = rng.Chance(1, 2);
        void* a = (useMalloc ? Original_Crt_Malloc : Original_Crt_OperatorNew)(size);
        void* b = (useMalloc ? ourMalloc : ourNew)(size);
        if (!S3RE_EXPECT_EQ(a == nullptr, b == nullptr)) {
            return;
        }
        if (a != nullptr) {
            S3RE_EXPECT_EQ(reinterpret_cast<std::uintptr_t>(a) & 7, reinterpret_cast<std::uintptr_t>(b) & 7);
            // Writable over the whole size (a block of the given size).
            static_cast<std::uint8_t*>(a)[size == 0 ? 0 : size - 1] = 1;
            static_cast<std::uint8_t*>(b)[size == 0 ? 0 : size - 1] = 1;
        }
        // Each freed by the other one's delete.
        ourDelete(a);
        Original_Crt_OperatorDelete(b);
        const std::uint32_t marker = rng.Next32();
        if (!S3RE_EXPECT_EQ(DeleteWithEax(Original_Crt_OperatorDelete, nullptr, marker),
                            DeleteWithEax(ourDelete, nullptr, marker))) {
            return;
        }
    }
}

void* __cdecl WrongCrtMalloc(std::uint32_t size) {
    return (size > 2048 && size < 0xffffffe0u) ? nullptr : NhMalloc(size, game::g_crtNewMode);
}

std::uint32_t __cdecl WrongCrtDelete(void* block) {
    S3RE_CALL(kFree, HostCrt_Free)(block);
    return 0;
}

}  // namespace

S3RE_TEST(CrtHeap_MatchOriginal) {
    CompareHeap(ctx, &Crt_OperatorNew, &Crt_Malloc, &Crt_OperatorDelete);
}

S3RE_TEST(CrtHeap_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 0x5E240002, true);
    CompareHeap(probe, &Crt_OperatorNew, &WrongCrtMalloc, &Crt_OperatorDelete);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 0x5E240003, true);
    CompareHeap(probe2, &Crt_OperatorNew, &Crt_Malloc, &WrongCrtDelete);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6

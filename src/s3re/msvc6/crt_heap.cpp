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

#include <cstdint>

namespace s3re::msvc6 {

// Our replacement called here (S3RE_CALL, game/call.h; msvc6/host_crt_heap.cpp,
// the host's _nh_malloc).
void* __cdecl HostCrt_NhMalloc(std::uint32_t size, std::int32_t newMode);
// The host's free (msvc6/host_crt_heap.cpp, a naked function).
void __cdecl HostCrt_Free(void* block);

namespace {

constexpr std::uintptr_t kNhMalloc = 0x00621796;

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
// (No 64-bit code reads the left-over EAX: 0.)
std::uint32_t __cdecl Crt_OperatorDelete(void* block) {
    HostCrt_Free(block);
    return 0;
}

}  // namespace s3re::msvc6

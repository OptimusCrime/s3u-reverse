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

#include "common/word_size.h"
#include "game/call.h"
#include "game/globals.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <new>

namespace s3re::msvc6 {

// Our replacement called here (msvc6/host_crt_heap.cpp,
// the host's _nh_malloc).
void* HostCrt_NhMalloc(std::uint32_t size, std::int32_t newMode);
// The host's free (msvc6/host_crt_heap.cpp, a naked function).
void HostCrt_Free(void* block);

namespace {

// The new handler is called when the heap is full (operator new's mode).
constexpr std::int32_t kCallNewHandler = 1;

void* NhMalloc(std::uint32_t size, std::int32_t newMode) {
    return HostCrt_NhMalloc(size, newMode);
}

}  // namespace

void* Crt_OperatorNew(std::uint32_t size);
void* Crt_Malloc(std::uint32_t size);
std::uint32_t Crt_OperatorDelete(void* block);

S3RE_FUNCTION(0x0061efb9, Crt_OperatorNew);
S3RE_FUNCTION(0x00621784, Crt_Malloc);
S3RE_FUNCTION(0x0061e4ef, Crt_OperatorDelete);

// Purpose: The game's operator new: a heap block (null only when the new
// handler gives up).
void* Crt_OperatorNew(std::uint32_t size) {
    return NhMalloc(size, kCallNewHandler);
}

// Purpose: malloc: a heap block, with the new-handler mode the C runtime
// was set to.
void* Crt_Malloc(std::uint32_t size) {
    return NhMalloc(size, game::g_crtNewMode);
}

// Purpose: The game's operator delete: gives the block back to the heap
// (free), EAX as free leaves it.
// (No 64-bit code reads the left-over EAX: 0.)
std::uint32_t Crt_OperatorDelete(void* block) {
    HostCrt_Free(block);
    return 0;
}

}  // namespace s3re::msvc6

// The game's objects are made with new and freed with delete, and both use
// the game's heap, whose blocks start out zeroed.
void* operator new(std::size_t size) {
    if (void* const block = s3re::msvc6::GameOperatorNew(static_cast<std::uint32_t>(size))) {
        return block;
    }
    throw std::bad_alloc();
}
void operator delete(void* block) noexcept { s3re::msvc6::GameOperatorDelete(block); }
void operator delete(void* block, std::size_t) noexcept { s3re::msvc6::GameOperatorDelete(block); }

#include "msvc6/game_heap.h"

#include "host/guard_heap.h"
#include "registration.h"

#include <cstddef>
#include <cstdlib>
#include <new>

namespace s3re::msvc6 {

S3RE_FUNCTION(0x0061efb9, GameOperatorNew);
S3RE_FUNCTION(0x0061e4ef, GameOperatorDelete);

void* GameOperatorNew(std::uint32_t size) {
    constexpr std::uint32_t kLargestBlock = 0x7fffffff;  // of a 32-bit program
    if (size > kLargestBlock) {
        return nullptr;
    }
    if (void* const block = host::GuardedBlock(size)) {
        return block;
    }
    return std::calloc(1, size == 0 ? 1 : size);
}

std::uint32_t GameOperatorDelete(void* block) {
    if (block != nullptr && !host::ReleaseGuardedBlock(block)) {
        std::free(block);
    }
    return 0;
}

}  // namespace s3re::msvc6

// The game's objects are made with new and freed with delete: their memory too starts out zeroed.
void* operator new(std::size_t size) {
    if (void* const block = s3re::msvc6::GameOperatorNew(static_cast<std::uint32_t>(size))) {
        return block;
    }
    throw std::bad_alloc();
}
void operator delete(void* block) noexcept { s3re::msvc6::GameOperatorDelete(block); }
void operator delete(void* block, std::size_t) noexcept { s3re::msvc6::GameOperatorDelete(block); }

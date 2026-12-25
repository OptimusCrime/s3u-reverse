// Memory pages (system/memory.h): ordinary blocks of the C library, always readable and
// writable.

#include "system/memory.h"

namespace s3re {

namespace {
constexpr std::uint32_t kPageReadWrite = 0x04;
constexpr std::uint32_t kPrivatePages = 0x20000;
}  // namespace

int ChangeMemoryAccess(void*, std::uintptr_t, std::uint32_t, std::uint32_t* old) {
    *old = kPageReadWrite;
    return 1;
}

// Every block the callers ask about is one of ours and in use to its end, which
// they know themselves: the answer covers more than any of them.
std::uint32_t DescribeMemory(const void* address, void* info, std::uintptr_t size) {
    auto* const region = static_cast<MemoryRegion*>(info);
    *region = {};
    region->start = const_cast<void*>(address);
    region->allocation_start = region->start;
    region->allocation_protection = kPageReadWrite;
    region->bytes = std::size_t{1} << 30;
    region->state = kPagesInUse;
    region->protection = kPageReadWrite;
    region->kind = kPrivatePages;
    return static_cast<std::uint32_t>(size);
}

}  // namespace s3re

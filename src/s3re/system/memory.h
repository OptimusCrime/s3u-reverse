#pragma once

// The program's memory pages as the system describes them.

#include <cstddef>
#include <cstdint>

namespace s3re {

// The state and the protection of pages.
constexpr std::uint32_t kPagesInUse = 0x1000;
constexpr std::uint32_t kPageNoAccess = 0x01;
constexpr std::uint32_t kPageReadOnly = 0x02;
constexpr std::uint32_t kPagePrivateCopy = 0x08;         // copied when written
constexpr std::uint32_t kPageCodeOnly = 0x10;            // run, not read
constexpr std::uint32_t kPageCodeReadWrite = 0x40;
constexpr std::uint32_t kPageCodePrivateCopy = 0x80;
constexpr std::uint32_t kPageGuard = 0x100;              // added to the others

// Pages next to each other with the same state and protection.
struct MemoryRegion {
    void* start;
    void* allocation_start;
    std::uint32_t allocation_protection;
    std::size_t bytes;
    std::uint32_t state;
    std::uint32_t protection;
    std::uint32_t kind;
};

// The processor and the size of its pages.
struct SystemProperties {
    std::uint32_t processor_architecture;
    std::uint32_t page_bytes;
    void* lowest_address;
    void* highest_address;
    std::uintptr_t processor_mask;
    std::uint32_t processors;
    std::uint32_t processor_type;
    std::uint32_t allocation_bytes;
    std::uint16_t processor_level;
    std::uint16_t processor_revision;
};

// Functions (Windows' own names: system/memory.cpp).

// What may be done with a range of memory.
int ChangeMemoryAccess(void* address, std::uintptr_t size, std::uint32_t protect, std::uint32_t* old);
// What a range of memory is.
std::uint32_t DescribeMemory(const void* address, void* info, std::uintptr_t size);

}  // namespace s3re

#pragma once

// Functions the compiler itself provides (return addresses, string
// instructions, atomic exchanges, byte order): the one place that includes
// their header.

#include <intrin.h>

#include <cstddef>

namespace s3re {

// rep movsd: copies `count` dwords upwards, also when the two overlap.
inline void MoveDwords(void* to, const void* from, std::size_t count) {
    __movsd(static_cast<unsigned long*>(to), static_cast<const unsigned long*>(from), count);
}

}  // namespace s3re

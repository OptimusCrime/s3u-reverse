#pragma once

// memcpy as MSVC 6 inlines it: rep movsd, then rep movsb. A forward copy,
// also for overlapping blocks; written with the intrinsics because the
// compiler would turn a plain loop into its own memcpy.

#include "system/compiler.h"

#include <cstdint>

namespace s3re::thirdparty {

inline void CopyBytes(void* dst, const void* src, std::uint32_t count) {
    __movsd(static_cast<unsigned long*>(dst), static_cast<const unsigned long*>(src), count / 4);
    const std::uint32_t copied = count & ~3u;
    __movsb(static_cast<unsigned char*>(dst) + copied, static_cast<const unsigned char*>(src) + copied, count % 4);
}

}  // namespace s3re::thirdparty

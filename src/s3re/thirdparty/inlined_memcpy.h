#pragma once

// memcpy as MSVC 6 inlines it: rep movsd, then rep movsb. A forward copy,
// also for overlapping blocks; written with the processor's own
// instructions (system/compiler.h) because the compiler would turn a plain loop into its own memcpy.

#include "system/compiler.h"

#include <cstdint>

namespace s3re::thirdparty {

inline void CopyBytes(void* dst, const void* src, std::uint32_t count) {
    CopyDwordsUpwards(dst, src, count / 4);
    const std::uint32_t copied = count & ~3u;
    CopyBytesUpwards(static_cast<std::uint8_t*>(dst) + copied, static_cast<const std::uint8_t*>(src) + copied,
                     count % 4);
}

}  // namespace s3re::thirdparty

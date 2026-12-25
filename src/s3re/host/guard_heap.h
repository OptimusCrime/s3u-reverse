#pragma once

// S3RE_GUARD_HEAP=1, to find overruns and uses after free in the 64-bit build
// (a size that was right for 32-bit pointers only): every block ends at a page
// nobody may touch, and a freed block's pages are never used again, so the
// faulting instruction is the bug. The portable program has clang's address check instead.

#include "common/word_size.h"

#include <cstdint>

namespace s3re::host {

#if S3RE_64BIT() && !defined(S3RE_PORTABLE)
// A zero-filled block, or null: not asked for, or the gigabyte of addresses is used up.
void* GuardedBlock(std::uint32_t size);
// False: not one of these blocks.
bool ReleaseGuardedBlock(void* block);
#else
inline void* GuardedBlock(std::uint32_t) { return nullptr; }
inline bool ReleaseGuardedBlock(void*) { return false; }
#endif

}  // namespace s3re::host

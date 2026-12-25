#pragma once

#include "common/word_size.h"

#if !S3RE_64BIT()

// Zeroes the stack below the caller's frame, so that a function called right
// afterwards finds zeros in the parts of its own frame it never initializes.
// Used by tests of originals that pass such bytes on (MSVC 6 string
// allocator bytes from uninitialized locals, docs/reimplementation_notes.md):
// the original then reads 0 there, which is the fixed value ours uses, and
// every other byte is still compared.

#include <windows.h>

#include <cstdint>
#include <type_traits>

namespace s3re::test {

__declspec(noinline) inline void ZeroStackBelow() {
    std::uint8_t area[0x8000];
    SecureZeroMemory(area, sizeof(area));  // not optimized away
}

// fn(args...) over a zeroed stack. The arguments are worked out before the
// zeroing: a call between it and fn (a helper that gives an argument) would
// leave its own frame there, with e.g. a saved register that holds fn.
template <typename R, typename... Params>
__declspec(noinline) R CallOnZeroedStack(R(__fastcall* fn)(Params...), std::type_identity_t<Params>... args) {
    ZeroStackBelow();
    return fn(args...);
}

}  // namespace s3re::test

#endif  // !S3RE_64BIT()

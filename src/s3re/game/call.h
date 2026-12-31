#pragma once

// The addresses of our functions, where the game keeps a function as a number.

#include <cstdint>

// The variable that holds a function's address under the address of the original it replaces, for the function
// pointers in the game's own tables (host/code_targets.cpp; registration.h, host/host_mode.h). GCC would give one
// inside an anonymous namespace a name of its own, although it is extern "C": there the name is said.
#if defined(__GNUC__) && !defined(__clang__)
#define S3RE_DETAIL_CODE_NAME(address) __asm__("s3re_code_" #address)
#else
#define S3RE_DETAIL_CODE_NAME(address)
#endif
#define S3RE_EXPORT_CODE(address, pointer)                                               \
    extern "C" const std::uintptr_t s3re_code_##address S3RE_DETAIL_CODE_NAME(address) = \
        reinterpret_cast<std::uintptr_t>(pointer)

namespace s3re {

// A function's address as a number: a callback, a destructor registered with atexit.
template <typename Fn>
inline std::uintptr_t CallAddress(Fn function) {
    return reinterpret_cast<std::uintptr_t>(function);
}

}  // namespace s3re

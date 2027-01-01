#pragma once

// A function's address as a number.

#include <cstdint>

namespace s3re {

// A function's address as a number: what a library takes for a callback.
template <typename Fn>
inline std::uintptr_t CallAddress(Fn function) {
    return reinterpret_cast<std::uintptr_t>(function);
}

}  // namespace s3re

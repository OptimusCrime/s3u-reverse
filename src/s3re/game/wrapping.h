#pragma once

// Sums that wrap around at 32 bits, as the original's.

#include <cstdint>

namespace s3re::game {

inline int Plus(int a, int b) {
    return static_cast<int>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}

inline int Minus(int a, int b) {
    return static_cast<int>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b));
}

}  // namespace s3re::game

#pragma once

// Sums that wrap around at 32 bits, as the original's.

#include <cstdint>

namespace s3re::game {

inline int Plus(int a, int b) {
    return a + b;
}

inline int Minus(int a, int b) {
    return a - b;
}

}  // namespace s3re::game

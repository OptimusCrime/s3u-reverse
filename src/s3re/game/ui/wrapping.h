#pragma once

// Sums that wrap around at 32 bits as the original's, for places computed from scroll positions and sizes.

#include <cstdint>

namespace s3re::game::ui {

inline std::int32_t Plus(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) + static_cast<std::uint32_t>(b));
}

inline std::int32_t Minus(std::int32_t a, std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) - static_cast<std::uint32_t>(b));
}

}  // namespace s3re::game::ui

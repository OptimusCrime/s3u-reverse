#pragma once

#include <cstdint>

namespace s3re::msvc6 {

// A floating-point number without its fraction, as the original's compiler converted it (_ftol 0x61fe98): through 64 bits,
// of which the low 32 stay; 0 for what isn't a number or has no place in 64 bits. The same on every processor.
inline std::int32_t Truncated(double value) {
    if (!(value > -9223372036854775808.0 && value < 9223372036854775808.0)) {
        return 0;
    }
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::int64_t>(value)));
}

}  // namespace s3re::msvc6

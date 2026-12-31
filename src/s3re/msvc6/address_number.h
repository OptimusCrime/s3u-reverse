#pragma once

// An address as a number that is never negative, for the pixel loops that ask whether it is aligned.

#include <cstdint>

namespace s3re::msvc6 {

__forceinline std::uint32_t AddressNumber(const void* address) noexcept {
    // x64-ok: only its low bits
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(address)) & 0x7fffffffu;
}

}  // namespace s3re::msvc6

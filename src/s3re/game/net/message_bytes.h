#pragma once

// Network messages as bytes and back (documented exception,
// docs/reimplementation_notes.md): one arrives as a buffer of bytes or dwords, and its first number says
// which struct it is.

#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>

namespace s3re::game {

template <typename Message, typename Unit>
__forceinline const Message* MessageAs(const Unit* message) noexcept {
    static_assert(std::is_integral_v<Unit>, "a buffer, not another message");
    return reinterpret_cast<const Message*>(message);
}

// A message to send: the first `size` bytes of its struct.
inline std::span<const std::uint8_t> AsBytes(const void* message, std::size_t size) {
    return {static_cast<const std::uint8_t*>(message), size};
}

}  // namespace s3re::game

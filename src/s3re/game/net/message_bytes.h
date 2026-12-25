#pragma once

// A received message as its type (documented exception,
// docs/reimplementation_notes.md): a network packet or DirectPlay system
// message arrives as a buffer of bytes or dwords, and its first number says
// which struct it is.

#include <type_traits>

namespace s3re::game {

template <typename Message, typename Unit>
__forceinline const Message* MessageAs(const Unit* message) noexcept {
    static_assert(std::is_integral_v<Unit>, "a buffer, not another message");
    return reinterpret_cast<const Message*>(message);
}

}  // namespace s3re::game

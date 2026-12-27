#pragma once

#include <atomic>

namespace s3re::game {

// A variable with which one thread tells another that what it wrote before is ready. On Intel
// processors plain writes and reads keep that order, as in the original (these are the same
// instructions); an ARM processor may turn them round.
template <typename Global, typename Value>
__forceinline void Publish(const Global& global, Value value) {
    std::atomic_ref(global.get()).store(value, std::memory_order_release);
}
template <typename Global>
__forceinline auto Published(const Global& global) {
    return std::atomic_ref(global.get()).load(std::memory_order_acquire);
}

}  // namespace s3re::game

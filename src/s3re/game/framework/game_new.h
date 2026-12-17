#pragma once

// The first half of the original's `new T(...)`: operator new (0x61efb9)
// gives a block for an object of class T, whose constructor the caller then
// runs on it (unless the block is null). The block's class is what the
// caller allocates it for, so this is the one place the untyped block
// becomes a T.

#include "msvc6/game_heap.h"

#include <cstdint>

namespace s3re::game::framework {

template <typename T>
T* AllocateObject(std::uint32_t bytes) {
    return static_cast<T*>(msvc6::GameOperatorNew(bytes));
}

}  // namespace s3re::game::framework

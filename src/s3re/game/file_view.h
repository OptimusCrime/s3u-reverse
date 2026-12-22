#pragma once

// Records inside a mapped data file (the GFX and SND files): the files hold
// byte offsets from their start, the game adds the address of the view.

#include <cstdint>

namespace s3re::game {

// The record `offset` bytes into the file mapped at `view` (32-bit sum, as
// the original's; `T` is what the file's format has there).
template <typename T>
const T* AtFileOffset(const std::uint8_t* view, std::uint32_t offset) {
    const void* const record = view + offset;
    return static_cast<const T*>(record);
}

}  // namespace s3re::game

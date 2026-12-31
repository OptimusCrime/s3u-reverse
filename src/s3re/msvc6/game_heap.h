#pragma once

#include <cstdint>

namespace s3re::msvc6 {

// The memory of the game's objects, always filled with zeros: the game reads some fields it never writes. Null: there is
// none, or more than 2 GB are asked for. (`new` takes its memory here too, but throws std::bad_alloc.)
void* GameOperatorNew(std::uint32_t size);
std::uint32_t GameOperatorDelete(void* block);  // always 0 (some of the original's functions return it)

}  // namespace s3re::msvc6

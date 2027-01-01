#pragma once

// The game's virtual classes are real C++ classes: each declares its virtual functions in the original's slot order
// and has a real constructor and destructor.
//
// - X_Construct(self) is `return ::new (self) X();` (the `::` because the class's own operator new hides placement
//   new); X_Destroy is `self->X::~X()`, and the deleting destructor calls it, then the game's operator delete for
//   bit 0 of the flags, as the original.
// - S3RE_GAME_HEAP_OPERATORS inside the class: `new X` / `delete x` use the game's operator new/delete.
// - Destructors are noexcept(false): the original (MSVC 6) lets an exception through a destructor.

#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace s3re::msvc6 {}  // namespace s3re::msvc6

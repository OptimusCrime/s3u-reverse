#pragma once

// The tests' exception filters have Windows' record; the game's code takes
// the same bytes by our name (system/exceptions.h).

#include "common/word_size.h"

#if !S3RE_64BIT()

#include "msvc6/catch_match.h"

#include <windows.h>

namespace s3re::test {

inline msvc6::Thrown ThrownOf(const EXCEPTION_RECORD* record) {
    return static_cast<msvc6::Thrown>(static_cast<const void*>(record));
}

}  // namespace s3re::test

#endif  // !S3RE_64BIT()

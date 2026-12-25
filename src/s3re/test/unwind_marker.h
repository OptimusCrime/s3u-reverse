#pragma once

#include "common/word_size.h"

#if !S3RE_64BIT()

// A throwing frame with an unwind action, for tests of catch (...) {
// cleanup; throw; } and of EH states: `thrower` (which throws a game C++
// exception) runs inside __try / __finally, and `marker` runs only when that
// frame is unwound (AbnormalTermination). A test records the marker in the
// same log as the cleanup's calls, so the order "inner frames unwound, then
// the catch block" (the original's) is compared: an SEH filter that cleans
// up in the search phase logs the cleanup before the marker.

#include <windows.h>

namespace s3re::test {

template <typename Thrower, typename Marker>
void ThrowUnwinding(Thrower thrower, Marker marker) {
    __try {
        thrower();
    } __finally {
        if (AbnormalTermination()) {
            marker();
        }
    }
}

}  // namespace s3re::test

#endif  // !S3RE_64BIT()

#pragma once

// The dialogs' access to the menu shared data: everything that touches it
// runs under its critical section, held by a local Win32::CLock.

#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "msvc6/try_finally.h"

#include <windows.h>

#include <cstdint>
#include <type_traits>

namespace s3re::game {

// Runs `body` (or body(lock)) while the shared data is locked. The lock is also released
// when `body` throws, as the original's unwinding does. The result is
// ~CLock's EAX, which some handlers return.
template <typename Body>
void WithSharedLock(MenuSharedData* shared, Body&& body) {
    framework::CLock lock;
    lock.Lock(shared->GetLock());
    S3RE_TRY {
        if constexpr (std::is_invocable_v<Body, const framework::CLock&>) {
            body(lock);
        } else {
            body();
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            lock.Unlock();
        }
    } S3RE_END;
    lock.Unlock();
}

}  // namespace s3re::game

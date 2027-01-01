#pragma once

// The dialogs' access to the menus' shared data: everything that touches it runs under its lock.

#include "game/framework/critical_section.h"
#include "game/net/menu_shared_layout.h"

#include <cstdint>

namespace s3re::game {

// Runs `body` while the shared data is locked.
template <typename Body>
void WithSharedLock(MenuSharedData* shared, Body&& body) {
    const GameLock locked(shared->GetLock());
    body();
}

}  // namespace s3re::game

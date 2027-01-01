#pragma once

// Making the menus' dialogs.

#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"

#include <memory>
#include <utility>

namespace s3re::game {

// The menus' screens are made by one template, so the callers' argument types
// needn't match the constructors' exactly.
template <typename Dialog, typename... Args>
std::unique_ptr<Dialog> NewScreen(Args&&... args) {
    return std::make_unique<Dialog>(std::forward<Args>(args)...);
}

}  // namespace s3re::game

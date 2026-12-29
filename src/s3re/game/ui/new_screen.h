#pragma once

// Making the menus' dialogs on the heap: the game's operator new and the
// dialog's constructor, as `new CMainMenu(...)` does in the original.

#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"

#include <cstdint>

namespace s3re::game {

// The sizes the original passes to operator new (a dialog with its virtual
// base).
// The menus' screens are made by one template, so the callers' argument types
// needn't match the constructors' exactly.
template <typename Dialog, typename... Args>
Dialog* NewScreen(Args... args) {
    return new Dialog(args...);
}

}  // namespace s3re::game

#pragma once

// Scripted menu runs (menu_script.cpp): --menu-script NAME
// (S3RE_MENU_SCRIPT) clicks through the game's menus from the menu
// thread's Update hook, for tools/check_menus.py.

namespace s3re::game::menus {
struct CDrawThread;
}

namespace s3re::tooling {

// Called by the menu thread's Update hook (savegame_start.cpp) before each
// Menus::CDrawThread::Update.
void DriveMenuScript(game::menus::CDrawThread* thread);

}  // namespace s3re::tooling

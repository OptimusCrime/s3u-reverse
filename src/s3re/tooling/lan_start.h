#pragma once

// LAN game tooling (lan_start.cpp): --lan-host / --lan-join (S3RE_LAN_ROLE,
// S3RE_LAN_NAME, S3RE_LAN_ADDRESS).

namespace s3re::game::menus {
struct CDrawThread;
}

namespace s3re::tooling {

// Called by the menu thread's Update hook (savegame_start.cpp) before each
// Menus::CDrawThread::Update: with --lan-host / --lan-join, clicks through
// the menus into a DirectPlay TCP/IP LAN game (main menu -> LAN -> the
// connection dialog -> New Game + OK (host) / Search + Join (join)).
void DriveLanGame(game::menus::CDrawThread* thread);

}  // namespace s3re::tooling

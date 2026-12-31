#pragma once

// Lobby tooling (lobby_start.cpp): --lobby-server, --lobby-logon,
// --lobby-password (S3RE_LOBBY_SERVER, S3RE_LOBBY_LOGON,
// S3RE_LOBBY_PASSWORD).

#include "containers/vector.h"
#include "msvc6/string.h"

#include <cstdint>

namespace s3re::game::menus {
struct CDrawThread;
}

namespace s3re::tooling {

// Empties the configuration's index server list (a
// WCValOrderedVector<String>, GameConfig +0x3c) and puts `server`
// ("host:port") in as its only entry, with the game's own vector and string
// code, the way GameConfig::ReadSettings 0x40d700 fills it from the
// registry.
void ReplaceIndexServers(containers::Vector<msvc6::String>& servers, const char* server);

// Called by the menu thread's Update (savegame_start.cpp) before each
// Menus::CDrawThread::Update: with --lobby-logon, clicks through the menus
// to the internet lobby logon (main menu -> Internet -> logon dialog: name,
// password, "log on").
void DriveLobbyLogon(game::menus::CDrawThread* thread);

}  // namespace s3re::tooling

#pragma once

// Lobby tooling (lobby_script.cpp): --lobby-script FILE (S3RE_LOBBY_SCRIPT),
// lobby actions in the chat channel and dumps of the client's lobby state
// for tools/check_lobby.py.

namespace s3re::game::menus {
struct CDrawThread;
}

namespace s3re::tooling {

// Whether a script was given and is not finished (reads it on the first call).
bool LobbyScriptGiven();

// Called from the menu thread's Update (through DriveLobbyLogon) while the
// lobby dialog shows the chat channel: runs the next step when its time
// has come. Returns false once the script is done (or stopped).
bool DriveLobbyScript(game::menus::CDrawThread* thread);

}  // namespace s3re::tooling

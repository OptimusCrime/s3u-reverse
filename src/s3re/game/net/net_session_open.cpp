// CNetSession: creating or joining a network game (Dirk\Net.cpp; one function in the original, 0x46ff80).

#include "game/framework/netsession_layout.h"
#include "game/framework/running_session.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/net/simulation_version.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstdint>
#include <string>

namespace s3re::game {

S3RE_METHOD(0x0046ff80, net::NetSession::CreateGame);

// Purpose: Creates the game's session, as its host: for the map's human players, with what the others need to know of
// our program.
void net::NetSession::CreateGame(const std::string& name, const std::string& password) {
    framework::CRunningSession game;
    game.flags = framework::session_flags::kSessionMigrateHost | framework::session_flags::kSessionKeepAlive;
    game.max_players = g_gameSettings->HumanPlayerCount();
    game.name = name;
    game.build[0] = net::OwnNetworkBuild()[0];
    game.build[1] = net::OwnNetworkBuild()[1];
    game.version = static_cast<std::uint32_t>(g_versionNumber.get());
    game.options = (static_cast<std::uint32_t>(g_gameSettings->RandomRaceAmazons()) & 0xff) != 0 ? 1 : 0;
    Host(game, password);
}

// Purpose: Joins a listed game.
void net::NetSession::JoinGame(const framework::CRunningSession& session, const std::string& password) {
    Join(session.instance, password);
}

}  // namespace s3re::game

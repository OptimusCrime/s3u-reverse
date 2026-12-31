// CLobbySession::GetLobbyServer (0x005c5730, Dirk\lobbyclient.cpp).

#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_errors_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "msvc6/string.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kErrorNoServer = 30;  // CLobbyClientError's code

}  // namespace

S3RE_METHOD(0x005c5730, lobby::LobbySession::GetLobbyServer);

// Purpose: the list of lobby servers: asks the lobby server list for it
// once, and returns the servers when its answer is there (an error when
// it named none).
lobby::LobbyServerVector lobby::LobbySession::GetLobbyServer() {
    lobby::LobbyServerVector list;
    if (connectionLost != 0) {
        return list;
    }
    const GameLock locked(lock);
    if (protocolPending == 0) {
        serverData.Clear();
        protocolPending = 1;
        answerReceived = 0;
        lobby::CLMGetLobbyServerList request;
        connection->SendProtocolMessage(server, &request, 0);
    }
    if (answerReceived != 0) {
        protocolPending = 0;
        answerReceived = 0;
        if (serverData.size() == 0) {
            const msvc6::String text(texts::kGetLobbyServer.c_str());
            throw new lobby::CLobbyClientError(&text, kErrorNoServer);
        }
        for (const lobby::ServerData& known : serverData) {
            list.Insert(framework::CLobbyServer{known});
        }
        indexServer = 0;
    }
    return list;
}

}  // namespace s3re::game

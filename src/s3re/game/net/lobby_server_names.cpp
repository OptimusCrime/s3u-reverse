// CLobbyClient::GetLobbyServerNames (0x005dccb0, Dirk\lobbyclient.cpp).

#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "registration.h"
#include "watcom/value_vector.h"

#include <string>

namespace s3re::game {

S3RE_METHOD(0x005dccb0, lobby::LobbyClient::GetLobbyServerNames);

// Purpose: the names of the lobby servers the player can choose from
// (none while the answer is awaited).
watcom::WCValSortedVector<std::string> lobby::LobbyClient::GetLobbyServerNames() {
    servers = session->GetLobbyServer();
    watcom::WCValSortedVector<std::string> names;
    for (const framework::CLobbyServer& server : servers) {
        if (!names.Contains(server.name)) {
            names.Insert(server.name);
        }
    }
    return names;
}

}  // namespace s3re::game

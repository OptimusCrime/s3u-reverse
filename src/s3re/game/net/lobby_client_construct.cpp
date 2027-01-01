// The lobby client's constructor (Dirk\lobbyclient.cpp): the addresses of the index servers are read from the texts
// ("host:port"). The session is made by NewSession.

#include "containers/vector.h"
#include "game/call.h"
#include "game/framework/thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "registration.h"
#include "msvc6/virtual_class.h"
#include "system/compiler.h"

#include <cstdint>
#include <cstring>
#include <new>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

using ServerTexts = containers::Vector<std::string>;

}  // namespace

S3RE_METHOD(0x005dc870, lobby::LobbyClient::LobbyClient);

lobby::LobbyClient::LobbyClient(ServerTexts& serverTexts, const framework::Guid* game) : session(nullptr) {
    application = *game;
    loggedIn = 0;
    unkB1 = 0;

    for (const std::string& text : serverTexts) {
        indexServerAddresses.Append(lobby::SocketAddress(&text));
    }
}

}  // namespace s3re::game

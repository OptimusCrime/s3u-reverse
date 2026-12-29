// CLobbyClient::LogonToServer (0x005dd090, Dirk\lobbyclient.cpp).

#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "msvc6/string.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

// CLobbySession::Logon's flags: LogonToServer's two arguments, and whether
// the client's loginArg is 1.
constexpr std::uint32_t kFlagA = 1;
constexpr std::uint32_t kFlagLoginArg = 2;
constexpr std::uint32_t kFlagB = 4;
constexpr std::uint32_t kLoginArgFlagged = 1;

// Logon's results.
constexpr std::uint32_t kLogonDone = 0;
constexpr std::uint32_t kLogonPending = 3;

}  // namespace

S3RE_METHOD(0x005dd090, lobby::LobbyClient::LogonToServer);

// Purpose: logs on to the lobby server the player chose in the lobby menu:
// collects the addresses of the servers with that name and lets the
// session log on to them. Called again until the logon isn't pending any more.
std::uint32_t lobby::LobbyClient::LogonToServer(const msvc6::String* server, bool a, bool b) {
    const std::uint32_t flags =
        (a ? kFlagA : 0) | (b ? kFlagB : 0) | (loginArg == kLoginArgFlagged ? kFlagLoginArg : 0);
    if (unkB1 == 0) {
        unkB1 = 1;
        serverName = *server;
        addresses.Clear();
        for (const framework::CLobbyServer& known : servers) {
            if (known.name == *server) {
                addresses.Append(lobby::SocketAddress(&known.address));
            }
        }
    }
    const std::uint32_t result = session->Logon(addresses.Plain(), &logon80, &logon90, flags, &logon6c);
    if (result == kLogonDone) {
        loggedIn = 1;
    }
    if (result != kLogonPending) {
        unkB1 = 0;
    }
    return result;
}

}  // namespace s3re::game

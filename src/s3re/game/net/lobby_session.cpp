// Small members of the lobby session (Dirk\lobbyclient.cpp).

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "registration.h"
#include "game/framework/framework_layout.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using lobby::LobbySession;
using lobby::StatusMessage;

namespace {

constexpr std::uint32_t kStatusConnectionError = 6;  // the status message's first value ...
constexpr std::uint32_t kStatusDetailError = 5;      // ... and second, for a lost connection

}  // namespace

S3RE_METHOD(0x005c4fe0, lobby::LobbySession::ReportConnectionError);

// Marks the session's connection as lost and queues a status message with the error's code for the lobby screens.
void lobby::LobbySession::ReportConnectionError(const framework::CException& error) {
    connectionLost = 1;
    statusList.push_back({kStatusConnectionError, kStatusDetailError, error.GetCode()});
}

S3RE_METHOD(0x005c6110, lobby::LobbySession::GetOwnPlayer);

// A copy of the own player's record (an empty one before the login has made it).
lobby::Player lobby::LobbySession::GetOwnPlayer() { return ownPlayer != nullptr ? *ownPlayer : lobby::Player(); }

S3RE_METHOD(0x005cbc70, lobby::LobbySession::TakeStatusMessage);

// Takes the oldest queued status message (connection errors, server notices) for the lobby screens; false when there is
// none.
bool lobby::LobbySession::TakeStatusMessage(s3re::game::lobby::StatusMessage* message) {
    if (statusList.empty()) {
        *message = StatusMessage();
        return false;
    }
    *message = statusList.front();
    statusList.pop_front();
    return true;
}

}  // namespace s3re::game

// Small members of LobbyClient::priv::CLobbySession (Dirk\lobbyclient.cpp
// and the code before it; layout lobby::LobbySession in
// lobby_client_layout.h). All thiscall; names are ours.
//
// ReportConnectionError (0x005c4fe0, was Unknown_sub_5c4fe0) (error) ret 4:
//   byte +0x7c = 1 (IsConnectionLost); a status message (6, 5, the error's
//   code: GetMemberDword18 0x613900 on `error`, a Win32 exception) built on
//   the stack (CStatusMessage(a, b, c) 0x5dc820) and appended to the status
//   queue (+0x18c).
// GetOwnPlayer (0x005c6110) (result) ret 4: the own player (+0x5c) copied
//   into result (CPlayer(const CPlayer&) 0x5da0a0), or an empty CPlayer
//   (0x5d9e20) when there is none. EAX = result.
// TakeStatusMessage (0x005cbc70) (message) ret 4: the oldest message of the status
//   queue (+0x18c) taken out into `message`, 1; with none: an empty message, 0.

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

// Purpose: marks the session's connection as lost and queues a status
// message with the error's code for the lobby screens.
void lobby::LobbySession::ReportConnectionError(framework::CException* error) {
    connectionLost = 1;
    statusList.push_back({kStatusConnectionError, kStatusDetailError, error->GetCode()});
}

S3RE_METHOD(0x005c6110, lobby::LobbySession::GetOwnPlayer);

// Purpose: a copy of the own player's record (an empty one before the
// login has made it).
lobby::Player lobby::LobbySession::GetOwnPlayer() { return ownPlayer != nullptr ? *ownPlayer : lobby::Player(); }

S3RE_METHOD(0x005cbc70, lobby::LobbySession::TakeStatusMessage);

// Purpose: takes the oldest queued status message (connection errors,
// server notices) for the lobby screens; false when there is none.
std::uint32_t lobby::LobbySession::TakeStatusMessage(s3re::game::lobby::StatusMessage* message) {
    if (statusList.empty()) {
        *message = StatusMessage();
        return 0;
    }
    *message = statusList.front();
    statusList.pop_front();
    return 1;
}

}  // namespace s3re::game

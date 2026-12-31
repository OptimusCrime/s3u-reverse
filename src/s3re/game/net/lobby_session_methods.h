#pragma once

// The methods of LobbySession that are functions of other files.

#include "game/call.h"
#include "game/net/lobby_client_layout.h"

#include <cstdint>

namespace s3re::watcom {

void LobbyClient_CLobbySession_SetVector60(s3re::game::lobby::LobbySession* self, const s3re::watcom::VectorBase* other);

}  // namespace s3re::watcom

namespace s3re::game::lobby {

__forceinline void LobbySession::SetVector60(const s3re::watcom::VectorBase* other) {
    return s3re::watcom::LobbyClient_CLobbySession_SetVector60(this, other);
}

}  // namespace s3re::game::lobby

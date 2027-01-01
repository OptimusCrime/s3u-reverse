#pragma once

// What protocol_player_state.cpp offers the other files.

#include "game/net/protocol_layout.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t Lobby_MessagesHaveOnlyIds0And1(void*, lobby_protocol::MessageVector* messages);

}  // namespace s3re::game

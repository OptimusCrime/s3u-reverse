#pragma once

// What protocol_lifetime.cpp offers the other files.

#include "game/class_types.h"
#include "game/net/message_handler.h"

#include <cstdint>

namespace s3re::game {

void Lobby_CPlayerIndex_Open(lobby_protocol::PlayerIndex* self, lobby::CLMMessageHandler* a, lobby::SocketAddress* b,
                             std::uint32_t c);
void Lobby_CPlayerIndex_Answer(lobby_protocol::PlayerIndex* self, lobby::CLMMessageHandler* a, lobby::SocketAddress* b,
                               std::uint32_t c, std::uint32_t accept, std::uint32_t value);

}  // namespace s3re::game

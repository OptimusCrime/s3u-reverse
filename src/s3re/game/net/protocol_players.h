#pragma once

// What protocol_players.cpp offers the other files.

#include "game/net/protocol_layout.h"

#include <cstdint>

namespace s3re::game {

lobby_protocol::TimeStamp* Lobby_CTimeStamp_Construct(lobby_protocol::TimeStamp* self, std::uint32_t t);
lobby_protocol::TimeStamp* Lobby_CTimeStamp_Now(lobby_protocol::TimeStamp* self);
std::uint32_t Lobby_CTimeStamp_Since(const lobby_protocol::TimeStamp* self, std::uint32_t t);
std::uint32_t Lobby_CTimeStamp_Set(lobby_protocol::TimeStamp* self, std::uint32_t t);

}  // namespace s3re::game

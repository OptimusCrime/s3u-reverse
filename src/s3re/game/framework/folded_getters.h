#pragma once

// What folded_getters.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t CFTPSession_BytesReceived(const framework::CFTPSession* self);
std::uint32_t CRequestType_GetValue(const net::CRequestType* self);
std::uint32_t GameConfig_NotificationLevel(const GameConfig* self);

}  // namespace s3re::game

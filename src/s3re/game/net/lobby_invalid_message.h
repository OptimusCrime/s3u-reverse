#pragma once

// What lobby_invalid_message.cpp offers the other files.

#include "game/class_types.h"

namespace s3re::game {

void Lobby_CLMMessageHandler_OnInvalidMessage(void*, const void*, framework::CLMGeneric* message);

}  // namespace s3re::game

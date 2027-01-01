#pragma once

// What lobby_serial_prompt.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>
#include <string>

namespace s3re::game {

void Lobby_ForgetLogin(CLogonDialog* self, std::uint32_t close);
std::string Lobby_AskSerial(CLogonDialog* self);

}  // namespace s3re::game

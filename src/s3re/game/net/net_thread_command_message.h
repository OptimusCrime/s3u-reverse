#pragma once

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t CNetThread_OnLogicRequest(net::NetThread* self, const std::uint8_t* message);

}  // namespace s3re::game

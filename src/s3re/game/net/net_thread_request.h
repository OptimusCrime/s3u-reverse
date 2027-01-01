#pragma once

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t CNetThread_OnNetRequest(net::NetThread* self, const std::uint8_t* message, std::uint32_t player);

}  // namespace s3re::game

#pragma once

// What net_schedule.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::tooling {

void OnNetRequestWithTooling(::s3re::game::net::NetThread* self, const std::uint8_t* message, std::uint32_t player);
void OnLogicRequestWithTooling(s3re::game::net::NetThread* self, const std::uint8_t* message);

}  // namespace s3re::tooling

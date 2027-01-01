#pragma once

// What net_thread_announce.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t CNetThread_OnNetAnnounce(net::NetThread* self, const std::uint8_t* packet);

}  // namespace s3re::game

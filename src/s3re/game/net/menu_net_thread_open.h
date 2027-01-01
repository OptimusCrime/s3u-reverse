#pragma once

// What menu_net_thread_open.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>
#include <string>

namespace s3re::game {

void MenuCNetThread_OpenSession(menus::CNetThread* self, framework::CRunningSession& session,
                                const std::string* playerName, const std::string* password, std::uint32_t lobby);

}  // namespace s3re::game

#pragma once

// What menu_net_thread_requests.cpp offers the other files.

#include "game/class_types.h"

#include <optional>
#include <string>

namespace s3re::game {

void MenuCNetThread_OpenConnection(menus::CNetThread* self, const std::optional<std::string>& address);
void MenuCNetThread_SelectSession(menus::CNetThread* self, const framework::CRunningSession& session);

}  // namespace s3re::game

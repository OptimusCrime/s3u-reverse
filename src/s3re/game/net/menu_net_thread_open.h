#pragma once

#include "game/class_types.h"

#include <cstdint>
#include <string>

namespace s3re::game {

void MenuCNetThread_OpenSession(menus::CNetThread* self, framework::CRunningSession& session,
                                const std::string* playerName, const std::string* password, std::uint32_t lobby);

}  // namespace s3re::game

#pragma once

#include "game/global_access.h"

#include <cstdint>

namespace s3re::game {

[[noreturn]] void LobbyAssertFailed(const GameText& condition, int line);

}  // namespace s3re::game

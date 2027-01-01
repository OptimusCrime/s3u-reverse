#pragma once

// What game_settings_slot_info.cpp offers the other files.

#include "game/class_types.h"
#include "game/ui/game_settings_layout.h"

#include <cstdint>

namespace s3re::game {

void GameSettings_ApplySlotInfo(GameSettings* self, SlotInfo info, framework::CPlayer* netPlayer,
                                std::uint32_t isLocal);

}  // namespace s3re::game
